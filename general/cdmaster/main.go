// Cocaine Diesel master server. Everything is plain HTTP, standard library only.
//
//	POST /announce  port=44400        game servers, every 5 minutes, once over IPv4 and once over IPv6
//	GET  /servers?protocol=-12345     the game: one "ip port" per line
//	GET  /servers.json                people and bots: same list with names, maps and player counts
//
// A server is only listed after it answers a UDP getinfo with a random
// challenge, sent to the address the announce came from. So nobody can list
// somebody else's IP, and a server behind a closed port gets told about it.
//
// Don't run it behind a reverse proxy, it needs to see the real addresses.
package main

import (
	"bytes"
	"cmp"
	"crypto/rand"
	"encoding/json"
	"errors"
	"flag"
	"fmt"
	"log"
	"net"
	"net/http"
	"net/netip"
	"slices"
	"strconv"
	"strings"
	"sync"
	"time"
)

const (
	gameName      = "CocaineDiesel"
	expireAfter   = 11 * time.Minute // two missed heartbeats
	maxServers    = 4096
	maxPerHost    = 32 // listed servers per IPv4 address or IPv6 /64
	maxChecks     = 128
	maxHostChecks = 4 // announces being checked at the same time per host
)

type Server struct {
	Address    string `json:"address"`
	Protocol   string `json:"protocol"`
	ID         string `json:"id"` // the same server has the same id on IPv4 and IPv6
	Name       string `json:"name"`
	Map        string `json:"map"`
	Players    int    `json:"players"`
	Bots       int    `json:"bots"`
	MaxPlayers int    `json:"max_players"`

	addr netip.AddrPort
	seen time.Time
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

func (m *Master) beginCheck(addr netip.AddrPort) bool {
	m.mu.Lock()
	defer m.mu.Unlock()
	host := hostOf(addr.Addr())
	if m.nchecks >= maxChecks || m.checks[host] >= maxHostChecks {
		return false
	}
	m.nchecks++
	m.checks[host]++
	return true
}

func (m *Master) endCheck(addr netip.AddrPort) {
	m.mu.Lock()
	defer m.mu.Unlock()
	host := hostOf(addr.Addr())
	m.nchecks--
	if m.checks[host]--; m.checks[host] == 0 {
		delete(m.checks, host)
	}
}

func (m *Master) add(server Server, now time.Time) bool {
	m.mu.Lock()
	defer m.mu.Unlock()
	if _, known := m.servers[server.addr]; !known {
		sameHost := 0
		for addr := range m.servers {
			if hostOf(addr.Addr()) == hostOf(server.addr.Addr()) {
				sameHost++
			}
		}
		if len(m.servers) >= maxServers || sameHost >= maxPerHost {
			return false
		}
		log.Printf("new server %s %q", server.addr, server.Name)
	}
	server.seen = now
	m.servers[server.addr] = server
	return true
}

func (m *Master) list(protocol string, now time.Time) []Server {
	m.mu.Lock()
	defer m.mu.Unlock()
	list := []Server{}
	for addr, server := range m.servers {
		if now.Sub(server.seen) > expireAfter {
			log.Printf("lost server %s %q", addr, server.Name)
			delete(m.servers, addr)
		} else if protocol == "" || protocol == server.Protocol {
			list = append(list, server)
		}
	}
	slices.SortFunc(list, func(a, b Server) int {
		return cmp.Or(b.Players-a.Players, a.addr.Compare(b.addr))
	})
	return list
}

// asks a game server for its info, like the old masters did
func (m *Master) query(addr netip.AddrPort) (Server, error) {
	// connected socket: the kernel drops packets from anybody else
	conn, err := net.DialUDP("udp", nil, net.UDPAddrFromAddrPort(addr))
	if err != nil {
		return Server{}, err
	}
	defer conn.Close()

	challenge := rand.Text()
	want := "\xff\xff\xff\xffinfoResponse\n\\challenge\\" + challenge + "\\"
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
			if info, ok := bytes.CutPrefix(buf[:n], []byte(want)); ok {
				return parseInfo(addr, string(info))
			}
		}
	}
	return Server{}, fmt.Errorf("no answer from %s, is UDP port %d open?", addr, addr.Port())
}

// key\value\key\value
func parseInfo(addr netip.AddrPort, info string) (Server, error) {
	fields := strings.Split(info, "\\")
	kv := map[string]string{}
	for i := 0; i+1 < len(fields); i += 2 {
		kv[fields[i]] = strings.ToValidUTF8(fields[i+1], "?")
	}
	if kv["gamename"] != gameName {
		return Server{}, errors.New("that's not a " + gameName + " server")
	}
	number := func(key string) int {
		n, _ := strconv.Atoi(kv[key])
		return n
	}
	return Server{
		addr:       addr,
		Address:    addr.String(),
		Protocol:   kv["protocol"],
		ID:         kv["serverid"],
		Name:       kv["sv_hostname"],
		Map:        kv["mapname"],
		Players:    max(0, number("clients")-number("bots")), // clients includes bots
		Bots:       number("bots"),
		MaxPlayers: number("sv_maxclients"),
	}, nil
}

func (m *Master) announce(w http.ResponseWriter, r *http.Request) {
	r.Body = http.MaxBytesReader(w, r.Body, 256)
	port, err := strconv.ParseUint(r.PostFormValue("port"), 10, 16)
	if err != nil || port == 0 {
		http.Error(w, "bad port", http.StatusBadRequest)
		return
	}

	// the address is never taken from the request, only from the connection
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
	addr := netip.AddrPortFrom(ip, uint16(port))

	if !m.beginCheck(addr) {
		http.Error(w, "too many announces, try again later", http.StatusTooManyRequests)
		return
	}
	defer m.endCheck(addr)

	server, err := m.query(addr)
	if err != nil {
		http.Error(w, err.Error(), http.StatusBadGateway)
		return
	}
	if !m.add(server, time.Now()) {
		http.Error(w, "server list is full", http.StatusServiceUnavailable)
		return
	}
	fmt.Fprintf(w, "listed as %s\n", addr)
}

func (m *Master) handler() http.Handler {
	mux := http.NewServeMux()
	mux.HandleFunc("POST /announce", m.announce)
	mux.HandleFunc("GET /servers", func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Content-Type", "text/plain; charset=utf-8")
		for _, server := range m.list(r.FormValue("protocol"), time.Now()) {
			fmt.Fprintln(w, server.addr.Addr(), server.addr.Port())
		}
	})
	mux.HandleFunc("GET /servers.json", func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Content-Type", "application/json")
		w.Header().Set("Access-Control-Allow-Origin", "*")
		json.NewEncoder(w).Encode(m.list(r.FormValue("protocol"), time.Now()))
	})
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
