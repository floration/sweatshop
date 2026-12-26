package main

import (
	"encoding/json"
	"fmt"
	"io"
	"net"
	"net/http"
	"net/http/httptest"
	"net/netip"
	"net/url"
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
	return "infoResponse\n\\challenge\\" + challenge + `\gamename\CocaineDiesel\protocol\-123\serverid\99` +
		`\sv_hostname\mike's house\mapname\carfentanil\sv_maxclients\16\g_needpass\\bots\2\clients\5`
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

func announce(t *testing.T, base string, port any) (int, string) {
	t.Helper()
	r, err := http.PostForm(base+"/announce", url.Values{"port": {fmt.Sprint(port)}})
	return read(t, r, err)
}

func get(t *testing.T, u string) string {
	t.Helper()
	r, err := http.Get(u)
	code, body := read(t, r, err)
	if code != 200 {
		t.Fatalf("%s: %d %s", u, code, body)
	}
	return body
}

func TestListed(t *testing.T) {
	for _, ip := range []string{"127.0.0.1", "::1"} {
		t.Run(ip, func(t *testing.T) {
			_, base := start(t, ip)
			port := fakeGame(t, ip, goodReply)
			for range 2 { // announcing again must not add it twice
				if code, body := announce(t, base, port); code != 200 {
					t.Fatal(code, body)
				}
			}
			want := fmt.Sprintf("%s %d\n", ip, port)
			if got := get(t, base+"/servers?protocol=-123"); got != want {
				t.Errorf("got %q, want %q", got, want)
			}
			if got := get(t, base+"/servers?protocol=5"); got != "" {
				t.Errorf("wrong protocol was listed: %q", got)
			}
			var list []Server
			if err := json.Unmarshal([]byte(get(t, base+"/servers.json")), &list); err != nil {
				t.Fatal(err)
			}
			s := list[0]
			if s.Name != "mike's house" || s.Map != "carfentanil" || s.Players != 3 || s.Bots != 2 || s.MaxPlayers != 16 || s.ID != "99" {
				t.Errorf("bad info %+v", s)
			}
		})
	}
}

func TestRefused(t *testing.T) {
	m, base := start(t, "127.0.0.1")
	silent, _ := net.ListenPacket("udp", "127.0.0.1:0")
	defer silent.Close()

	cases := map[string]any{
		"no answer":       silent.LocalAddr().(*net.UDPAddr).Port,
		"wrong challenge": fakeGame(t, "127.0.0.1", func(string) string { return goodReply("guess") }),
		"other game": fakeGame(t, "127.0.0.1", func(c string) string {
			return strings.Replace(goodReply(c), "CocaineDiesel", "Warsow", 1)
		}),
		"port 0": 0, "port 65536": 65536, "port text": "abc", "huge body": strings.Repeat("1", 1000),
	}
	for name, port := range cases {
		if code, body := announce(t, base, port); code == 200 {
			t.Errorf("%s was listed: %s", name, body)
		} else {
			t.Logf("%s: %d %s", name, code, strings.TrimSpace(body))
		}
	}

	m.allowPrivate = false
	if code, _ := announce(t, base, fakeGame(t, "127.0.0.1", goodReply)); code != http.StatusForbidden {
		t.Errorf("loopback gave %d", code)
	}
	if got := get(t, base+"/servers"); got != "" {
		t.Errorf("list should be empty: %q", got)
	}
}

func TestLimits(t *testing.T) {
	m := newMaster()
	now := time.Now()
	add := func(ip string, port int) bool {
		return m.add(Server{addr: netip.AddrPortFrom(netip.MustParseAddr(ip), uint16(port))}, now)
	}
	for i := range maxPerHost {
		if !add(fmt.Sprintf("2001:db8::%x", i+1), 44400) {
			t.Fatal("refused too early")
		}
	}
	if add("2001:db8::ffff", 44400) {
		t.Error("one /64 went over its limit")
	}
	if !add("2001:db8::1", 44400) {
		t.Error("a listed server couldn't refresh")
	}
	if !add("2001:db8:0:1::1", 44400) || !add("192.0.2.1", 44400) {
		t.Error("other hosts were refused")
	}
	if n := len(m.list("", now.Add(expireAfter))); n != maxPerHost+2 {
		t.Error("expired too early, left:", n)
	}
	if n := len(m.list("", now.Add(expireAfter+time.Second))); n != 0 || len(m.servers) != 0 {
		t.Error("didn't expire, left:", n)
	}

	a := netip.MustParseAddrPort("192.0.2.1:1")
	for range maxHostChecks {
		if !m.beginCheck(a) {
			t.Fatal("check refused too early")
		}
	}
	if m.beginCheck(a) {
		t.Error("too many checks for one host")
	}
	for range maxHostChecks {
		m.endCheck(a)
	}
	if m.nchecks != 0 || len(m.checks) != 0 {
		t.Error("checks leaked")
	}
}
