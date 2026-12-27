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

func start(t *testing.T, ip string) string {
	l, err := net.Listen("tcp", net.JoinHostPort(ip, "0"))
	if err != nil {
		t.Skip("no socket on ", ip, ": ", err)
	}
	m := &Master{servers: map[netip.AddrPort]Server{}}
	s := httptest.NewUnstartedServer(m.handler())
	s.Listener.Close()
	s.Listener = l
	s.Start()
	t.Cleanup(s.Close)
	return s.URL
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

// the bytes are written out by hand on purpose, this is what sv_master.cpp sends
const (
	version = 0xf1020304
	port    = "\x70\xad" // 44400
	info    = "mike's house\x00carfentanil\x00\x03\x10\x01"
	good    = "\x04\x03\x02\xf1" + "\x00" + port + info
)

func TestListed(t *testing.T) {
	for _, c := range []struct{ ip, address, right, wrong string }{
		{"127.0.0.1", "\x04\x7f\x00\x00\x01", "ipv4=1", "ipv6=1"},
		{"::1", "\x06" + strings.Repeat("\x00", 15) + "\x01", "ipv6=1", "ipv4=1"},
	} {
		t.Run(c.ip, func(t *testing.T) {
			base := start(t, c.ip)
			for range 2 { // a second heartbeat must not add it twice
				if code, body := send(t, base, good); code != 200 || body != "" {
					t.Fatal(code, body)
				}
			}
			q := func(version uint32, game int, ip string) string {
				return fmt.Sprintf("%s/servers?version=%d&game=%d&%s", base, version, game, ip)
			}
			want := c.address + port + info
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
	base := start(t, "127.0.0.1")
	for name, body := range map[string]string{
		"port 0":     good[:5] + "\x00\x00" + good[7:],
		"game 64":    good[:4] + "\x40" + good[5:],
		"extra byte": good + "\x00",
		"long name":  good[:7] + strings.Repeat("a", 128) + "\x00map\x00\x00\x00\x00",
		"long map":   good[:7] + "name\x00" + strings.Repeat("a", 64) + "\x00\x00\x00\x00",
		"huge":       good + strings.Repeat("a", 5000),
	} {
		if code, _ := send(t, base, body); code != 400 {
			t.Errorf("%s gave %d", name, code)
		}
	}
	for i := range good { // cut off anywhere
		if _, ok := parseHeartbeat([]byte(good[:i])); ok {
			t.Errorf("parsed only %d bytes", i)
		}
	}
	if _, got := get(t, base+"/servers.json"); got != "[]\n" {
		t.Errorf("list should be empty: %q", got)
	}
}

func TestLimits(t *testing.T) {
	m := &Master{servers: map[netip.AddrPort]Server{}}
	now := time.Now()
	add := func(ip string) bool {
		return m.add(Server{Address: netip.AddrPortFrom(netip.MustParseAddr(ip), 44400), seen: now})
	}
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
	if m.expire(now.Add(expireAfter)); len(m.servers) != maxPerHost+2 {
		t.Error("expired too early, left:", len(m.servers))
	}
	if m.expire(now.Add(expireAfter + time.Second)); len(m.servers) != 0 {
		t.Error("didn't expire, left:", len(m.servers))
	}
}
