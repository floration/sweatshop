// Cocaine Diesel master server, mike's protocol over plain HTTP. Standard library only.
//
//	POST /heartbeat                                 body: Heartbeat, every 5 minutes, once over IPv4 and once over IPv6
//	GET  /servers?version=1&game=0&ipv4=1&ipv6=1    Query in the URL, body: Response
//	GET  /servers.json                              everything, for websites and bots
//
// Little endian, no padding. str ends with a 0 byte like MSG_WriteString, bool is a u8,
// IPAndPort is u8 4 or 6, then 4 or 16 bytes, then u16 port. Server[] runs to the end of the body.
//
// A server is only listed after it answers a UDP getinfo with a random
// challenge, sent to the address the heartbeat came from. So nobody can list
// somebody else's IP, and a server behind a closed port gets told about it.
//
// Don't run it behind a reverse proxy, it needs to see the real addresses.
package main

import (
	"bytes"
	"crypto/rand"
	"encoding/binary"
	"encoding/json"
	"flag"
	"fmt"
	"io"
	"log"
	"net"
	"net/http"
	"net/netip"
	"slices"
	"strconv"
	"sync"
	"time"
)

const (
	expireAfter   = 11 * time.Minute // two missed heartbeats
	maxServers    = 4096
	maxPerHost    = 32 // listed servers per IPv4 address or IPv6 /64
	maxChecks     = 128
	maxHostChecks = 4 // heartbeats being checked at the same time per host
)

type ServerInfo struct {
	Name        string `json:"name"`
	Map         string `json:"map"`
	Players     uint8  `json:"players"`
	MaxPlayers  uint8  `json:"max_players"`
	HasPassword bool   `json:"has_password"`
}

type Heartbeat struct {
	Version uint32
	Game    uint8 // u6
	Port    uint16
	Info    ServerInfo
}

type Server struct {
	Address netip.AddrPort `json:"address"`
	Version uint32         `json:"version"`
	Game    uint8          `json:"game"`
	Info    ServerInfo     `json:"info"`
	seen    time.Time
}

func parseHeartbeat(b []byte) (h Heartbeat, ok bool) {
	if len(b) < 7 {
		return h, false
	}
	h.Version = binary.LittleEndian.Uint32(b)
	h.Game = b[4]
	h.Port = binary.LittleEndian.Uint16(b[5:])
	name, b, ok1 := bytes.Cut(b[7:], []byte{0})
	mapname, b, ok2 := bytes.Cut(b, []byte{0})
	if !ok1 || !ok2 || len(b) != 3 || len(name) > 127 || len(mapname) > 63 || h.Game > 63 || h.Port == 0 {
		return h, false
	}
	h.Info = ServerInfo{string(name), string(mapname), b[0], b[1], b[2] != 0}
	return h, true
}

func appendServer(b []byte, s Server) []byte {
	ip := s.Address.Addr()
	family := byte(4)
	if ip.Is6() {
		family = 6
	}
	b = append(b, family)
	b = append(b, ip.AsSlice()...)
	b = binary.LittleEndian.AppendUint16(b, s.Address.Port())
	b = append(b, s.Info.Name+"\x00"+s.Info.Map+"\x00"...)
	b = append(b, s.Info.Players, s.Info.MaxPlayers, 0)
	if s.Info.HasPassword {
		b[len(b)-1] = 1
	}
	return b
}

type Master struct {
	allowPrivate bool // LAN testing
	tries        int
	tryTimeout   time.Duration

	mu      sync.Mutex
	servers map[netip.AddrPort]Server
	checks  map[netip.Prefix]int
	nchecks int
}

func newMaster() *Master {
	return &Master{
		tries:      3,
		tryTimeout: time.Second,
		servers:    map[netip.AddrPort]Server{},
		checks:     map[netip.Prefix]int{},
	}
}

// one IPv6 customer gets at least a /64, so count that as one host
func hostOf(ip netip.Addr) netip.Prefix {
	bits := 32
	if ip.Is6() {
		bits = 64
	}
	prefix, _ := ip.Prefix(bits)
	return prefix
}

func (m *Master) beginCheck(host netip.Prefix) bool {
	m.mu.Lock()
	defer m.mu.Unlock()
	if m.nchecks >= maxChecks || m.checks[host] >= maxHostChecks {
		return false
	}
	m.nchecks++
	m.checks[host]++
	return true
}

func (m *Master) endCheck(host netip.Prefix) {
	m.mu.Lock()
	defer m.mu.Unlock()
	m.nchecks--
	if m.checks[host]--; m.checks[host] == 0 {
		delete(m.checks, host)
	}
}

func (m *Master) add(s Server) bool {
	m.mu.Lock()
	defer m.mu.Unlock()
	if _, known := m.servers[s.Address]; !known {
		sameHost := 0
		for addr := range m.servers {
			if hostOf(addr.Addr()) == hostOf(s.Address.Addr()) {
				sameHost++
			}
		}
		if len(m.servers) >= maxServers || sameHost >= maxPerHost {
			return false
		}
		log.Printf("new server %s %q", s.Address, s.Info.Name)
	}
	m.servers[s.Address] = s
	return true
}

func (m *Master) list(now time.Time, want func(Server) bool) []Server {
	m.mu.Lock()
	defer m.mu.Unlock()
	list := []Server{}
	for addr, s := range m.servers {
		if now.Sub(s.seen) > expireAfter {
			log.Printf("lost server %s %q", addr, s.Info.Name)
			delete(m.servers, addr)
		} else if want(s) {
			list = append(list, s)
		}
	}
	slices.SortFunc(list, func(a, b Server) int { return a.Address.Compare(b.Address) })
	return list
}

// is there really a game server at this address?
func (m *Master) check(addr netip.AddrPort) error {
	// connected socket: the kernel drops packets from anybody else
	conn, err := net.DialUDP("udp", nil, net.UDPAddrFromAddrPort(addr))
	if err != nil {
		return err
	}
	defer conn.Close()

	challenge := rand.Text()
	want := []byte("\xff\xff\xff\xffinfoResponse\n\\challenge\\" + challenge + "\\")
	buf := make([]byte, 4096)
	for range m.tries {
		deadline := time.Now().Add(m.tryTimeout)
		conn.SetDeadline(deadline)
		conn.Write([]byte("\xff\xff\xff\xffgetinfo " + challenge + "\n"))
		for {
			n, err := conn.Read(buf)
			if err != nil {
				time.Sleep(time.Until(deadline)) // "port unreachable" comes back at once
				break
			}
			if bytes.HasPrefix(buf[:n], want) {
				return nil
			}
		}
	}
	return fmt.Errorf("no answer from %s, is UDP port %d open?", addr, addr.Port())
}

func (m *Master) heartbeat(w http.ResponseWriter, r *http.Request) {
	body, err := io.ReadAll(http.MaxBytesReader(w, r.Body, 256))
	h, ok := parseHeartbeat(body)
	if err != nil || !ok {
		http.Error(w, "bad heartbeat", http.StatusBadRequest)
		return
	}

	// the IP is never taken from the heartbeat, only from the connection
	remote, err := netip.ParseAddrPort(r.RemoteAddr)
	if err != nil {
		http.Error(w, "bad address", http.StatusInternalServerError)
		return
	}
	ip := remote.Addr().Unmap().WithZone("")
	if !m.allowPrivate && (!ip.IsGlobalUnicast() || ip.IsPrivate()) {
		http.Error(w, "private address "+ip.String(), http.StatusForbidden)
		return
	}

	if !m.beginCheck(hostOf(ip)) {
		http.Error(w, "too many heartbeats, try again later", http.StatusTooManyRequests)
		return
	}
	defer m.endCheck(hostOf(ip))

	addr := netip.AddrPortFrom(ip, h.Port)
	if err := m.check(addr); err != nil {
		http.Error(w, err.Error(), http.StatusBadGateway)
		return
	}
	if !m.add(Server{addr, h.Version, h.Game, h.Info, time.Now()}) {
		http.Error(w, "server list is full", http.StatusServiceUnavailable)
	}
}

func (m *Master) query(w http.ResponseWriter, r *http.Request) {
	q := r.URL.Query()
	version, err1 := strconv.ParseUint(q.Get("version"), 10, 32)
	game, err2 := strconv.ParseUint(q.Get("game"), 10, 6)
	if err1 != nil || err2 != nil {
		http.Error(w, "bad query", http.StatusBadRequest)
		return
	}
	ipv4, ipv6 := q.Get("ipv4") == "1", q.Get("ipv6") == "1"

	response := []byte{}
	for _, s := range m.list(time.Now(), func(s Server) bool {
		is6 := s.Address.Addr().Is6()
		return s.Version == uint32(version) && s.Game == uint8(game) && (is6 && ipv6 || !is6 && ipv4)
	}) {
		response = appendServer(response, s)
	}
	w.Header().Set("Content-Type", "application/octet-stream")
	w.Write(response)
}

func (m *Master) queryJSON(w http.ResponseWriter, r *http.Request) {
	w.Header().Set("Content-Type", "application/json")
	w.Header().Set("Access-Control-Allow-Origin", "*")
	json.NewEncoder(w).Encode(m.list(time.Now(), func(Server) bool { return true }))
}

func (m *Master) handler() http.Handler {
	mux := http.NewServeMux()
	mux.HandleFunc("POST /heartbeat", m.heartbeat)
	mux.HandleFunc("GET /servers", m.query)
	mux.HandleFunc("GET /servers.json", m.queryJSON)
	return mux
}

func main() {
	m := newMaster()
	listen := flag.String("listen", ":27950", "address to listen on, IPv4 and IPv6")
	flag.BoolVar(&m.allowPrivate, "allow-private", false, "also list LAN and loopback addresses, for testing")
	flag.Parse()

	server := &http.Server{
		Addr:           *listen,
		Handler:        m.handler(),
		ReadTimeout:    5 * time.Second,
		WriteTimeout:   15 * time.Second,
		IdleTimeout:    15 * time.Second,
		MaxHeaderBytes: 8 << 10,
	}
	log.Printf("listening on %s", *listen)
	log.Fatal(server.ListenAndServe())
}
