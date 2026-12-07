//go:build !windows

package main

import (
	"testing"
	"unsafe"
)

// The Win32 structs must match the Windows x64 layout (checked on any 64-bit OS).
func TestStructSizes(t *testing.T) {
	if unsafe.Sizeof(uintptr(0)) != 8 {
		t.Skip("64-bit only")
	}
	for name, got := range map[string]uintptr{
		"WNDCLASSEXW": unsafe.Sizeof(wndClassEx{}), "MSG": unsafe.Sizeof(msgT{}),
		"PIXELFORMATDESCRIPTOR": unsafe.Sizeof(pixelFormatDescriptor{}), "RECT": unsafe.Sizeof(rect{}),
	} {
		want := map[string]uintptr{"WNDCLASSEXW": 80, "MSG": 48, "PIXELFORMATDESCRIPTOR": 40, "RECT": 16}[name]
		if got != want {
			t.Errorf("%s is %d bytes, want %d", name, got, want)
		}
	}
}

func TestTitleAndCodes(t *testing.T) {
	buf, w, h := buildTitle(1920, 803)
	lit := 0
	for i := 0; i < len(buf); i += 4 {
		if buf[i] > 128 {
			lit++
		}
	}
	if lit < w*h/200 {
		t.Fatalf("title mask looks empty (%d lit pixels)", lit)
	}
	newShot(0)
	for _, kind := range []int{1, 2} {
		shot.codes = kind
		if n := len(buildCodes(960, 402)); n != 960*402*4 {
			t.Fatalf("codes buffer size %d", n)
		}
	}
}
