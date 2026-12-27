// Cocaine Diesel master server, mike's protocol over plain HTTP.
//
//	POST /heartbeat                                 body: Heartbeat, every 5 minutes, once over IPv4 and once over IPv6
//	GET  /servers?version=1&game=0&ipv4=1&ipv6=1    Query in the URL, body: Response
//	GET  /servers.json                              everything, for websites and bots
//
// Little endian, no padding. str ends with a 0 byte like MSG_WriteString, bool is a u8,
// IPAndPort is u8 4 or 6, then 4 or 16 bytes, then u16 port. Server[] runs to the end of the body.
//
// Servers are listed under the IP the heartbeat came from, so don't put a reverse proxy in front.
package main

import (
	"bytes"
	"encoding/binary"
	"encoding/json"
	"flag"
	"io"
	"log"
	"net/http"
	"net/netip"
	"slices"
	"strconv"
	"sync"
	"time"
)

const (
	expireAfter = 11 * time.Minute // two missed heartbeats
	maxServers  = 4096
	maxPerHost  = 32 // per IPv4 address or IPv6 /64
)

type ServerInfo struct {
	Name        string `json:"name"`
	Map         string `json:"map"`
	Players     uint8  `json:"players"`
	MaxPlayers  uint8  `json:"max_players"`
	HasPassword bool   `json:"has_password"`
}

type Heartbeat struct {
	Version uint32     `json:"version"`
	Game    uint8      `json:"game"` // u6
	Port    uint16     `json:"-"`
	Info    ServerInfo `json:"info"`
}

type Server struct {
	Address netip.AddrPort `json:"address"`
	Heartbeat
	seen time.Time
}

type Master struct {
	mu      sync.Mutex
	servers map[netip.AddrPort]Server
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

func sameHost(a, b netip.Addr) bool {
	if a.Is6() && b.Is6() {
		prefix, _ := a.Prefix(64)
		return prefix.Contains(b)
	}
	return a == b
}

func (m *Master) add(s Server) bool {
	m.mu.Lock()
	defer m.mu.Unlock()
	if _, known := m.servers[s.Address]; !known {
		n := 0
		for addr := range m.servers {
			if sameHost(addr.Addr(), s.Address.Addr()) {
				n++
			}
		}
		if n >= maxPerHost || len(m.servers) >= maxServers {
			return false
		}
	}
	m.servers[s.Address] = s
	return true
}

func (m *Master) list(want func(Server) bool) []Server {
	m.mu.Lock()
	defer m.mu.Unlock()
	list := []Server{}
	for _, s := range m.servers {
		if want(s) {
			list = append(list, s)
		}
	}
	slices.SortFunc(list, func(a, b Server) int { return a.Address.Compare(b.Address) })
	return list
}

func (m *Master) expire(now time.Time) {
	m.mu.Lock()
	defer m.mu.Unlock()
	for addr, s := range m.servers {
		if now.Sub(s.seen) > expireAfter {
			delete(m.servers, addr)
		}
	}
}

func (m *Master) heartbeat(w http.ResponseWriter, r *http.Request) {
	body, err := io.ReadAll(http.MaxBytesReader(w, r.Body, 256))
	h, ok := parseHeartbeat(body)
	remote, err2 := netip.ParseAddrPort(r.RemoteAddr)
	if err != nil || err2 != nil || !ok {
		http.Error(w, "bad heartbeat", http.StatusBadRequest)
		return
	}
	addr := netip.AddrPortFrom(remote.Addr().Unmap().WithZone(""), h.Port)
	if !m.add(Server{addr, h, time.Now()}) {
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
	response := []byte{}
	for _, s := range m.list(func(s Server) bool {
		family := "ipv4"
		if s.Address.Addr().Is6() {
			family = "ipv6"
		}
		return s.Version == uint32(version) && s.Game == uint8(game) && q.Get(family) == "1"
	}) {
		response = appendServer(response, s)
	}
	w.Header().Set("Content-Type", "application/octet-stream")
	w.Write(response)
}

func (m *Master) handler() http.Handler {
	mux := http.NewServeMux()
	mux.HandleFunc("POST /heartbeat", m.heartbeat)
	mux.HandleFunc("GET /servers", m.query)
	mux.HandleFunc("GET /servers.json", func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Content-Type", "application/json")
		json.NewEncoder(w).Encode(m.list(func(Server) bool { return true }))
	})
	return mux
}

func main() {
	listen := flag.String("listen", ":27950", "address to listen on, IPv4 and IPv6")
	flag.Parse()
	m := &Master{servers: map[netip.AddrPort]Server{}}
	go func() {
		for now := range time.Tick(time.Minute) {
			m.expire(now)
		}
	}()
	server := &http.Server{Addr: *listen, Handler: m.handler(), ReadTimeout: 5 * time.Second, WriteTimeout: 15 * time.Second}
	log.Fatal(server.ListenAndServe())
}
