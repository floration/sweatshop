package main

import (
	"encoding/json"
	"fmt"
	"io"
	"net"
	"net/http"
	"net/http/httptest"
	"net/netip"
	"strings"
	"testing"
	"time"
)

// answers getinfo the way SVC_MasterServerResponse in sv_oob.cpp does
func fakeGame(t *testing.T, ip string, reply func(challenge string) string) int {
	conn, err := net.ListenUDP("udp", &net.UDPAddr{IP: net.ParseIP(ip)})
	if err != nil {
		t.Skip("no socket on ", ip, ": ", err)
	}
	t.Cleanup(func() { conn.Close() })
	go func() {
		buf := make([]byte, 1500)
		for {
			n, from, err := conn.ReadFromUDP(buf)
			if err != nil {
				return
			}
			challenge, ok := strings.CutPrefix(string(buf[:n]), "\xff\xff\xff\xffgetinfo ")
			if !ok {
				t.Errorf("unexpected packet %q", buf[:n])
			}
			conn.WriteToUDP([]byte("\xff\xff\xff\xff"+reply(strings.TrimSuffix(challenge, "\n"))), from)
		}
	}()
	return conn.LocalAddr().(*net.UDPAddr).Port
}

func goodReply(challenge string) string {
	return "infoResponse\n\\challenge\\" + challenge + `\gamename\CocaineDiesel\protocol\-123\clients\5`
}

func start(t *testing.T, ip string) (*Master, string) {
	m := newMaster()
	m.allowPrivate = true
	m.tries = 2
	m.tryTimeout = 100 * time.Millisecond
	l, err := net.Listen("tcp", net.JoinHostPort(ip, "0"))
	if err != nil {
		t.Skip("no socket on ", ip, ": ", err)
	}
	s := httptest.NewUnstartedServer(m.handler())
	s.Listener.Close()
	s.Listener = l
	s.Start()
	t.Cleanup(s.Close)
	return m, s.URL
}

func read(t *testing.T, r *http.Response, err error) (int, string) {
	t.Helper()
	if err != nil {
		t.Fatal(err)
	}
	defer r.Body.Close()
	body, _ := io.ReadAll(r.Body)
	return r.StatusCode, string(body)
}

func send(t *testing.T, base string, body string) (int, string) {
	t.Helper()
	r, err := http.Post(base+"/heartbeat", "application/octet-stream", strings.NewReader(body))
	return read(t, r, err)
}

func get(t *testing.T, u string) (int, string) {
	t.Helper()
	r, err := http.Get(u)
	return read(t, r, err)
}

func u16(port int) string { return string([]byte{byte(port), byte(port >> 8)}) }

const info = "mike's house\x00carfentanil\x00\x03\x10\x01"

// the bytes are written out by hand on purpose, this is what sv_master.cpp sends
func beat(port int) string { return "\x04\x03\x02\xf1" + "\x00" + u16(port) + info }

const version = 0xf1020304

func TestListed(t *testing.T) {
	for _, c := range []struct{ ip, address, right, wrong string }{
		{"127.0.0.1", "\x04\x7f\x00\x00\x01", "ipv4=1", "ipv6=1"},
		{"::1", "\x06" + strings.Repeat("\x00", 15) + "\x01", "ipv6=1", "ipv4=1"},
	} {
		t.Run(c.ip, func(t *testing.T) {
			_, base := start(t, c.ip)
			port := fakeGame(t, c.ip, goodReply)
			for range 2 { // a second heartbeat must not add it twice
				if code, body := send(t, base, beat(port)); code != 200 || body != "" {
					t.Fatal(code, body)
				}
			}
			q := func(version uint32, game int, ip string) string {
				return fmt.Sprintf("%s/servers?version=%d&game=%d&%s", base, version, game, ip)
			}
			want := c.address + u16(port) + info
			for u, want := range map[string]string{
				q(version, 0, c.right):             want,
				q(version, 0, c.right+"&"+c.wrong): want,
				q(version, 0, c.wrong):             "",
				q(version, 1, c.right):             "",
				q(version+1, 0, c.right):           "",
			} {
				if code, got := get(t, u); code != 200 || got != want {
					t.Errorf("%s: %d %q, want %q", u, code, got, want)
				}
			}
			for _, bad := range []string{"", "?version=x&game=0", "?version=1&game=64", "?version=4294967296&game=0"} {
				if code, _ := get(t, base+"/servers"+bad); code != 400 {
					t.Errorf("query %q gave %d", bad, code)
				}
			}
			_, body := get(t, base+"/servers.json")
			var list []Server
			if err := json.Unmarshal([]byte(body), &list); err != nil || len(list) != 1 {
				t.Fatal(err, body)
			}
			if s := list[0]; s.Version != version || s.Info != (ServerInfo{"mike's house", "carfentanil", 3, 16, true}) {
				t.Errorf("bad info %+v", s)
			}
		})
	}
}

func TestRefused(t *testing.T) {
	m, base := start(t, "127.0.0.1")
	silent, _ := net.ListenPacket("udp", "127.0.0.1:0")
	defer silent.Close()
	port := fakeGame(t, "127.0.0.1", goodReply)
	good := beat(port)

	for name, body := range map[string]string{
		"no answer":       beat(silent.LocalAddr().(*net.UDPAddr).Port),
		"wrong challenge": beat(fakeGame(t, "127.0.0.1", func(string) string { return goodReply("guess") })),
		"port 0":          beat(0),
		"game 64":         good[:4] + "\x40" + good[5:],
		"extra byte":      good + "\x00",
		"long name":       good[:7] + strings.Repeat("a", 128) + "\x00map\x00\x00\x00\x00",
		"long map":        good[:7] + "name\x00" + strings.Repeat("a", 64) + "\x00\x00\x00\x00",
		"huge":            good + strings.Repeat("a", 5000),
	} {
		code, reply := send(t, base, body)
		if code == 200 {
			t.Errorf("%s was listed", name)
		}
		t.Logf("%s: %d %s", name, code, strings.TrimSpace(reply))
	}
	for i := range good { // cut off anywhere
		if _, ok := parseHeartbeat([]byte(good[:i])); ok {
			t.Errorf("parsed only %d bytes", i)
		}
	}

	m.allowPrivate = false
	if code, _ := send(t, base, good); code != http.StatusForbidden {
		t.Errorf("loopback gave %d", code)
	}
	if _, got := get(t, base+"/servers.json"); got != "[]\n" {
		t.Errorf("list should be empty: %q", got)
	}
}

func TestLimits(t *testing.T) {
	m := newMaster()
	now := time.Now()
	add := func(ip string) bool {
		return m.add(Server{Address: netip.AddrPortFrom(netip.MustParseAddr(ip), 44400), seen: now})
	}
	all := func(Server) bool { return true }
	for i := range maxPerHost {
		if !add(fmt.Sprintf("2001:db8::%x", i+1)) {
			t.Fatal("refused too early")
		}
	}
	if add("2001:db8::ffff") {
		t.Error("one /64 went over its limit")
	}
	if !add("2001:db8::1") {
		t.Error("a listed server couldn't refresh")
	}
	if !add("2001:db8:0:1::1") || !add("192.0.2.1") {
		t.Error("other hosts were refused")
	}
	if n := len(m.list(now.Add(expireAfter), all)); n != maxPerHost+2 {
		t.Error("expired too early, left:", n)
	}
	if n := len(m.list(now.Add(expireAfter+time.Second), all)); n != 0 || len(m.servers) != 0 {
		t.Error("didn't expire, left:", n)
	}

	host := hostOf(netip.MustParseAddr("192.0.2.1"))
	for range maxHostChecks {
		if !m.beginCheck(host) {
			t.Fatal("check refused too early")
		}
	}
	if m.beginCheck(host) {
		t.Error("too many checks for one host")
	}
	for range maxHostChecks {
		m.endCheck(host)
	}
	if m.nchecks != 0 || len(m.checks) != 0 {
		t.Error("checks leaked")
	}
}
