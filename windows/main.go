//go:build windows

// Eclectic Designs screensaver — Windows build (.scr)
// Pure Go + Win32 + OpenGL through syscall (no cgo, no DLLs to ship).
//
//	/s            run as the screensaver (all monitors)
//	/p <hwnd>     draw the small preview inside Screen Saver Settings
//	/c            settings (there are none — shows a note)
//	/w            run in a normal window for testing (Esc to close)
//
// Build (from any OS):  GOOS=windows GOARCH=amd64 go build -ldflags "-H windowsgui -s -w" -o EclecticDesigns.scr
package main

import (
	"math"
	"math/rand"
	"os"
	"runtime"
	"strconv"
	"strings"
	"syscall"
	"time"
	"unsafe"
)

var (
	user32   = syscall.NewLazyDLL("user32.dll")
	gdi32    = syscall.NewLazyDLL("gdi32.dll")
	kernel32 = syscall.NewLazyDLL("kernel32.dll")
	opengl32 = syscall.NewLazyDLL("opengl32.dll")

	pRegisterClassExW    = user32.NewProc("RegisterClassExW")
	pCreateWindowExW     = user32.NewProc("CreateWindowExW")
	pDefWindowProcW      = user32.NewProc("DefWindowProcW")
	pDestroyWindow       = user32.NewProc("DestroyWindow")
	pPeekMessageW        = user32.NewProc("PeekMessageW")
	pTranslateMessage    = user32.NewProc("TranslateMessage")
	pDispatchMessageW    = user32.NewProc("DispatchMessageW")
	pPostQuitMessage     = user32.NewProc("PostQuitMessage")
	pGetDC               = user32.NewProc("GetDC")
	pGetClientRect       = user32.NewProc("GetClientRect")
	pGetCursorPos        = user32.NewProc("GetCursorPos")
	pSetCursor           = user32.NewProc("SetCursor")
	pLoadCursorW         = user32.NewProc("LoadCursorW")
	pIsWindow            = user32.NewProc("IsWindow")
	pGetSystemMetrics    = user32.NewProc("GetSystemMetrics")
	pEnumDisplayMonitors = user32.NewProc("EnumDisplayMonitors")
	pSetProcessDPIAware  = user32.NewProc("SetProcessDPIAware")
	pMessageBoxW         = user32.NewProc("MessageBoxW")
	pSetForegroundWindow = user32.NewProc("SetForegroundWindow")
	pChoosePixelFormat   = gdi32.NewProc("ChoosePixelFormat")
	pSetPixelFormat      = gdi32.NewProc("SetPixelFormat")
	pSwapBuffers         = gdi32.NewProc("SwapBuffers")
	pGetModuleHandleW    = kernel32.NewProc("GetModuleHandleW")
	pWglCreateContext    = opengl32.NewProc("wglCreateContext")
	pWglMakeCurrent      = opengl32.NewProc("wglMakeCurrent")
	pWglGetProcAddress   = opengl32.NewProc("wglGetProcAddress")
)

// ---- OpenGL ----
const (
	glTEXTURE_2D         = 0x0DE1
	glRGBA               = 0x1908
	glUNSIGNED_BYTE      = 0x1401
	glTEXTURE_MIN_FILTER = 0x2801
	glTEXTURE_MAG_FILTER = 0x2800
	glTEXTURE_WRAP_S     = 0x2802
	glTEXTURE_WRAP_T     = 0x2803
	glLINEAR             = 0x2601
	glCLAMP_TO_EDGE      = 0x812F
	glTRIANGLES          = 0x0004
	glCOLOR_BUFFER_BIT   = 0x4000
	glFLOAT              = 0x1406
	glARRAY_BUFFER       = 0x8892
	glSTATIC_DRAW        = 0x88E4
	glFRAGMENT_SHADER    = 0x8B30
	glVERTEX_SHADER      = 0x8B31
	glCOMPILE_STATUS     = 0x8B81
	glLINK_STATUS        = 0x8B82
	glFRAMEBUFFER        = 0x8D40
	glCOLOR_ATTACHMENT0  = 0x8CE0
	glTEXTURE0           = 0x84C0
	glUNPACK_ALIGNMENT   = 0x0CF5
)

var (
	glViewport, glGenTextures, glDeleteTextures, glBindTexture, glTexImage2D, glTexParameteri uintptr
	glDrawArrays, glClear, glPixelStorei                                                      uintptr
	glCreateShader, glShaderSource, glCompileShader, glGetShaderiv, glGetShaderInfoLog        uintptr
	glCreateProgram, glAttachShader, glBindAttribLocation, glLinkProgram, glGetProgramiv      uintptr
	glGetProgramInfoLog, glUseProgram, glGetUniformLocation, glUniform1fv, glUniform2fv       uintptr
	glUniform3fv, glUniform4fv, glUniform1i, glGenBuffers, glBindBuffer, glBufferData         uintptr
	glEnableVertexAttribArray, glVertexAttribPointer, glGenFramebuffers, glDeleteFramebuffers uintptr
	glBindFramebuffer, glFramebufferTexture2D, glActiveTexture, wglSwapIntervalEXT            uintptr
)

func call(p uintptr, a ...uintptr) uintptr { r, _, _ := syscall.SyscallN(p, a...); return r }

func glProc(name string) uintptr {
	b := append([]byte(name), 0)
	r, _, _ := pWglGetProcAddress.Call(uintptr(unsafe.Pointer(&b[0])))
	if r > 3 && r != ^uintptr(0) {
		return r
	}
	if p := opengl32.NewProc(name); p.Find() == nil {
		return p.Addr()
	}
	return 0
}

func loadGL() {
	must := func(names ...string) uintptr {
		for _, n := range names {
			if p := glProc(n); p != 0 {
				return p
			}
		}
		fail("OpenGL function " + names[0] + " is missing. Please update your graphics driver.")
		return 0
	}
	glViewport, glGenTextures, glDeleteTextures = must("glViewport"), must("glGenTextures"), must("glDeleteTextures")
	glBindTexture, glTexImage2D, glTexParameteri = must("glBindTexture"), must("glTexImage2D"), must("glTexParameteri")
	glDrawArrays, glClear, glPixelStorei = must("glDrawArrays"), must("glClear"), must("glPixelStorei")
	glCreateShader, glShaderSource, glCompileShader = must("glCreateShader"), must("glShaderSource"), must("glCompileShader")
	glGetShaderiv, glGetShaderInfoLog = must("glGetShaderiv"), must("glGetShaderInfoLog")
	glCreateProgram, glAttachShader, glBindAttribLocation = must("glCreateProgram"), must("glAttachShader"), must("glBindAttribLocation")
	glLinkProgram, glGetProgramiv, glGetProgramInfoLog = must("glLinkProgram"), must("glGetProgramiv"), must("glGetProgramInfoLog")
	glUseProgram, glGetUniformLocation = must("glUseProgram"), must("glGetUniformLocation")
	glUniform1fv, glUniform2fv, glUniform3fv, glUniform4fv = must("glUniform1fv"), must("glUniform2fv"), must("glUniform3fv"), must("glUniform4fv")
	glUniform1i, glGenBuffers, glBindBuffer, glBufferData = must("glUniform1i"), must("glGenBuffers"), must("glBindBuffer"), must("glBufferData")
	glEnableVertexAttribArray, glVertexAttribPointer = must("glEnableVertexAttribArray"), must("glVertexAttribPointer")
	glGenFramebuffers = must("glGenFramebuffers", "glGenFramebuffersEXT")
	glDeleteFramebuffers = must("glDeleteFramebuffers", "glDeleteFramebuffersEXT")
	glBindFramebuffer = must("glBindFramebuffer", "glBindFramebufferEXT")
	glFramebufferTexture2D = must("glFramebufferTexture2D", "glFramebufferTexture2DEXT")
	glActiveTexture = must("glActiveTexture", "glActiveTextureARB")
	wglSwapIntervalEXT = glProc("wglSwapIntervalEXT")
}

func fail(msg string) {
	t, _ := syscall.UTF16PtrFromString(msg)
	c, _ := syscall.UTF16PtrFromString("Eclectic Designs")
	pMessageBoxW.Call(0, uintptr(unsafe.Pointer(t)), uintptr(unsafe.Pointer(c)), 0x10)
	os.Exit(1)
}

func compileShader(typ uint32, src string) uint32 {
	s := uint32(call(glCreateShader, uintptr(typ)))
	b := append([]byte(src), 0)
	p := &b[0]
	call(glShaderSource, uintptr(s), 1, uintptr(unsafe.Pointer(&p)), 0)
	runtime.KeepAlive(b)
	call(glCompileShader, uintptr(s))
	var ok int32
	call(glGetShaderiv, uintptr(s), glCOMPILE_STATUS, uintptr(unsafe.Pointer(&ok)))
	if ok == 0 {
		log := make([]byte, 4096)
		call(glGetShaderInfoLog, uintptr(s), 4096, 0, uintptr(unsafe.Pointer(&log[0])))
		fail("Shader error:\n" + strings.TrimRight(string(log), "\x00"))
	}
	return s
}

type prog struct {
	id   uint32
	locs map[string]int32
}

func newProgram(fs string) *prog {
	p := uint32(call(glCreateProgram))
	call(glAttachShader, uintptr(p), uintptr(compileShader(glVERTEX_SHADER, vertSrc)))
	call(glAttachShader, uintptr(p), uintptr(compileShader(glFRAGMENT_SHADER, fs)))
	a := []byte("a\x00")
	call(glBindAttribLocation, uintptr(p), 0, uintptr(unsafe.Pointer(&a[0])))
	call(glLinkProgram, uintptr(p))
	var ok int32
	call(glGetProgramiv, uintptr(p), glLINK_STATUS, uintptr(unsafe.Pointer(&ok)))
	if ok == 0 {
		log := make([]byte, 4096)
		call(glGetProgramInfoLog, uintptr(p), 4096, 0, uintptr(unsafe.Pointer(&log[0])))
		fail("Shader link error:\n" + strings.TrimRight(string(log), "\x00"))
	}
	return &prog{p, map[string]int32{}}
}

func (p *prog) loc(name string) uintptr {
	l, ok := p.locs[name]
	if !ok {
		b := append([]byte(name), 0)
		l = int32(call(glGetUniformLocation, uintptr(p.id), uintptr(unsafe.Pointer(&b[0]))))
		p.locs[name] = l
	}
	return uintptr(l)
}

var fbuf [4]float32 // uniforms go through the *fv calls (pointers only, no float registers)

func (p *prog) f1(n string, a float32) {
	fbuf[0] = a
	call(glUniform1fv, p.loc(n), 1, uintptr(unsafe.Pointer(&fbuf[0])))
}
func (p *prog) f2(n string, a, b float32) {
	fbuf[0], fbuf[1] = a, b
	call(glUniform2fv, p.loc(n), 1, uintptr(unsafe.Pointer(&fbuf[0])))
}
func (p *prog) f3(n string, v [3]float32) {
	fbuf[0], fbuf[1], fbuf[2] = v[0], v[1], v[2]
	call(glUniform3fv, p.loc(n), 1, uintptr(unsafe.Pointer(&fbuf[0])))
}
func (p *prog) f4(n string, a, b, c, d float32) {
	fbuf[0], fbuf[1], fbuf[2], fbuf[3] = a, b, c, d
	call(glUniform4fv, p.loc(n), 1, uintptr(unsafe.Pointer(&fbuf[0])))
}
func (p *prog) i1(n string, v int32) { call(glUniform1i, p.loc(n), uintptr(v)) }

func texParams() {
	call(glTexParameteri, glTEXTURE_2D, glTEXTURE_MIN_FILTER, glLINEAR)
	call(glTexParameteri, glTEXTURE_2D, glTEXTURE_MAG_FILTER, glLINEAR)
	call(glTexParameteri, glTEXTURE_2D, glTEXTURE_WRAP_S, glCLAMP_TO_EDGE)
	call(glTexParameteri, glTEXTURE_2D, glTEXTURE_WRAP_T, glCLAMP_TO_EDGE)
}

func genTexture() uint32 {
	var t uint32
	call(glGenTextures, 1, uintptr(unsafe.Pointer(&t)))
	return t
}

// upload a top-down RGBA buffer (rows flipped for OpenGL)
func uploadRGBA(tex uint32, w, h int, topDown []byte) {
	flip := make([]byte, w*h*4)
	for y := 0; y < h; y++ {
		copy(flip[(h-1-y)*w*4:(h-y)*w*4], topDown[y*w*4:(y+1)*w*4])
	}
	call(glBindTexture, glTEXTURE_2D, uintptr(tex))
	call(glPixelStorei, glUNPACK_ALIGNMENT, 1)
	call(glTexImage2D, glTEXTURE_2D, 0, glRGBA, uintptr(w), uintptr(h), 0, glRGBA, glUNSIGNED_BYTE, uintptr(unsafe.Pointer(&flip[0])))
	runtime.KeepAlive(flip)
	texParams()
}

// ======================= renderer =======================
type view struct{ x, y, w, h int } // viewport in window GL coords (bottom-left origin)

var (
	sceneProg, postProg               *prog
	sceneTex, fbo, titleTex, codesTex uint32
	sw, sh, codesW, codesH            int
	views                             []view
	lastF                             int64 = -1
	t0                                time.Time
)

func setupViews(vs []view) {
	views = vs
	maxW, maxH := 2, 2
	for _, v := range vs {
		if bw, bh := letterboxed(v.w, v.h); bw*bh > maxW*maxH {
			maxW, maxH = bw, bh
		}
	}
	sw, sh = int(float64(maxW)*renderScale), int(float64(maxH)*renderScale)
	if sw < 2 {
		sw = 2
	}
	if sh < 2 {
		sh = 2
	}
	if sceneTex != 0 {
		call(glDeleteTextures, 1, uintptr(unsafe.Pointer(&sceneTex)))
	}
	if fbo != 0 {
		call(glDeleteFramebuffers, 1, uintptr(unsafe.Pointer(&fbo)))
	}
	sceneTex = genTexture()
	call(glBindTexture, glTEXTURE_2D, uintptr(sceneTex))
	call(glTexImage2D, glTEXTURE_2D, 0, glRGBA, uintptr(sw), uintptr(sh), 0, glRGBA, glUNSIGNED_BYTE, 0)
	texParams()
	call(glGenFramebuffers, 1, uintptr(unsafe.Pointer(&fbo)))
	call(glBindFramebuffer, glFRAMEBUFFER, uintptr(fbo))
	call(glFramebufferTexture2D, glFRAMEBUFFER, glCOLOR_ATTACHMENT0, glTEXTURE_2D, uintptr(sceneTex), 0)
	call(glBindFramebuffer, glFRAMEBUFFER, 0)
	t, tw, th := buildTitle(maxW, maxH)
	uploadRGBA(titleTex, tw, th, t)
	codesW, codesH = maxW/2, maxH/2
	if codesW < 2 {
		codesW = 2
	}
	if codesH < 2 {
		codesH = 2
	}
	if haveShot {
		uploadRGBA(codesTex, codesW, codesH, buildCodes(codesW, codesH))
	}
}

func initGL(vs []view) {
	loadGL()
	if wglSwapIntervalEXT != 0 {
		call(wglSwapIntervalEXT, 1)
	}
	sceneProg, postProg = newProgram(sceneSrc), newProgram(postSrc)
	tri := []float32{-1, -1, 3, -1, -1, 3}
	var vb uint32
	call(glGenBuffers, 1, uintptr(unsafe.Pointer(&vb)))
	call(glBindBuffer, glARRAY_BUFFER, uintptr(vb))
	call(glBufferData, glARRAY_BUFFER, uintptr(len(tri)*4), uintptr(unsafe.Pointer(&tri[0])), glSTATIC_DRAW)
	runtime.KeepAlive(tri)
	call(glEnableVertexAttribArray, 0)
	call(glVertexAttribPointer, 0, 2, glFLOAT, 0, 0, 0)
	titleTex, codesTex = genTexture(), genTexture()
	setupViews(vs)
	t0 = time.Now()
}

func render(winW, winH int) bool {
	T := time.Since(t0).Seconds()
	F := int64(math.Floor(T * filmFPS))
	if F == lastF {
		return false
	}
	lastF = F
	Tq := float64(F) / filmFPS
	if !haveShot || Tq-shot.start >= shot.dur {
		newShot(Tq)
		uploadRGBA(codesTex, codesW, codesH, buildCodes(codesW, codesH))
	}
	age := Tq - shot.start
	k := int(math.Round(age * filmFPS))
	fr := float32(F % 997)

	call(glBindFramebuffer, glFRAMEBUFFER, uintptr(fbo))
	call(glViewport, 0, 0, uintptr(sw), uintptr(sh))
	call(glUseProgram, uintptr(sceneProg.id))
	sp := sceneProg
	sp.f2("uRes", float32(sw), float32(sh))
	sp.f1("uT", float32(age+shot.toff))
	sp.f1("uAge", float32(age))
	sp.f1("uFrame", fr)
	sp.f1("uId", float32(shot.id))
	if shot.strobe {
		sp.f1("uVar", float32(F%2))
	} else {
		sp.f1("uVar", 0)
	}
	sp.f1("uDrift", shot.drift)
	sp.f4("uSeed", shot.seed[0], shot.seed[1], shot.seed[2], shot.seed[3])
	call(glDrawArrays, glTRIANGLES, 0, 3)

	call(glBindFramebuffer, glFRAMEBUFFER, 0)
	call(glViewport, 0, 0, uintptr(winW), uintptr(winH))
	call(glClear, glCOLOR_BUFFER_BIT)
	pp := postProg
	call(glUseProgram, uintptr(pp.id))
	call(glActiveTexture, glTEXTURE0)
	call(glBindTexture, glTEXTURE_2D, uintptr(sceneTex))
	pp.i1("uTex", 0)
	call(glActiveTexture, glTEXTURE0+1)
	call(glBindTexture, glTEXTURE_2D, uintptr(titleTex))
	pp.i1("uTitle", 1)
	call(glActiveTexture, glTEXTURE0+2)
	call(glBindTexture, glTEXTURE_2D, uintptr(codesTex))
	pp.i1("uCodes", 2)
	call(glActiveTexture, glTEXTURE0)
	flash := shot.cutFx == 1 && k == 0
	pp.f1("uFrame", fr)
	pp.f1("uCutK", float32(k))
	pp.f1("uCutFx", float32(shot.cutFx))
	pp.f1("uExpo", shot.expo)
	pp.f1("uWig", titleWiggle)
	if titleInvert {
		pp.f1("uTitleInv", 1)
	} else {
		pp.f1("uTitleInv", 0)
	}
	pp.f3("uTitleCol", titleColor)
	pp.f3("uTitleHalo", titleHalo)
	if shot.id == titleScene && !flash {
		pp.f1("uTitleOn", 1)
	} else {
		pp.f1("uTitleOn", 0)
	}
	if shot.codes != 0 && !flash {
		pp.f1("uCodesOn", 1)
	} else {
		pp.f1("uCodesOn", 0)
	}
	for _, v := range views {
		bw, bh := letterboxed(v.w, v.h)
		call(glViewport, uintptr(v.x), uintptr(v.y), uintptr(v.w), uintptr(v.h))
		pp.f4("uBox", float32(v.x+(v.w-bw)/2), float32(v.y+(v.h-bh)/2), float32(bw), float32(bh))
		pp.f2("uCodeOff", float32((rand.Float64()-.5)*1.5/float64(bw)), float32((rand.Float64()-.5)*1.5/float64(bh)))
		call(glDrawArrays, glTRIANGLES, 0, 3)
	}
	return true
}

// ======================= Win32 =======================
const (
	wmDESTROY       = 0x0002
	wmSIZE          = 0x0005
	wmCLOSE         = 0x0010
	wmQUIT          = 0x0012
	wmERASEBKGND    = 0x0014
	wmACTIVATEAPP   = 0x001C
	wmSETCURSOR     = 0x0020
	wmKEYDOWN       = 0x0100
	wmSYSKEYDOWN    = 0x0104
	wmSYSCOMMAND    = 0x0112
	wmMOUSEMOVE     = 0x0200
	wmLBUTTONDOWN   = 0x0201
	wmRBUTTONDOWN   = 0x0204
	wmMBUTTONDOWN   = 0x0207
	scSCREENSAVE    = 0xF140
	scMONITORPOWER  = 0xF170
	wsPOPUP         = 0x80000000
	wsCHILD         = 0x40000000
	wsVISIBLE       = 0x10000000
	wsOVERLAPPEDWIN = 0x00CF0000
	wsEXTOPMOST     = 0x00000008
	csOWNDC         = 0x0020
	cwUSEDEFAULT    = 0x80000000
)

var (
	saverMode, quit, sized bool
	startPt                point
	havePt                 bool
	started                time.Time
	winW, winH             int
)

func closeSaver(hwnd uintptr) {
	if time.Since(started) > 700*time.Millisecond { // ignore the jitter that arrives while starting
		pDestroyWindow.Call(hwnd)
	}
}

func wndProc(hwnd, msg, wp, lp uintptr) uintptr {
	switch msg {
	case wmDESTROY:
		pPostQuitMessage.Call(0)
		return 0
	case wmERASEBKGND:
		return 1
	case wmSIZE:
		winW, winH = int(lp&0xFFFF), int((lp>>16)&0xFFFF)
		sized = true
	case wmSETCURSOR:
		if saverMode {
			pSetCursor.Call(0)
			return 1
		}
	case wmSYSCOMMAND:
		if saverMode && (wp&0xFFF0 == scSCREENSAVE || wp&0xFFF0 == scMONITORPOWER) {
			return 0
		}
	case wmKEYDOWN, wmSYSKEYDOWN:
		if saverMode {
			closeSaver(hwnd)
			return 0
		}
		if wp == 0x1B { // Esc in windowed mode
			pDestroyWindow.Call(hwnd)
			return 0
		}
	case wmLBUTTONDOWN, wmRBUTTONDOWN, wmMBUTTONDOWN:
		if saverMode {
			closeSaver(hwnd)
			return 0
		}
	case wmMOUSEMOVE:
		if saverMode {
			var pt point
			pGetCursorPos.Call(uintptr(unsafe.Pointer(&pt)))
			if !havePt {
				startPt, havePt = pt, true
			} else if abs32(pt.X-startPt.X) > 4 || abs32(pt.Y-startPt.Y) > 4 {
				closeSaver(hwnd)
			}
		}
	case wmACTIVATEAPP:
		if saverMode && wp == 0 {
			closeSaver(hwnd)
		}
	}
	r, _, _ := pDefWindowProcW.Call(hwnd, msg, wp, lp)
	return r
}

func abs32(v int32) int32 {
	if v < 0 {
		return -v
	}
	return v
}

func main() {
	runtime.LockOSThread()
	mode, parent := parseArgs()
	if mode == "x" { // preview requested without a window to draw in
		return
	}
	if mode == "c" {
		t, _ := syscall.UTF16PtrFromString("Eclectic Designs screensaver\n\nThere are no settings to change.")
		c, _ := syscall.UTF16PtrFromString("Eclectic Designs")
		pMessageBoxW.Call(parent, uintptr(unsafe.Pointer(t)), uintptr(unsafe.Pointer(c)), 0x40)
		return
	}
	pSetProcessDPIAware.Call()
	saverMode = mode == "s"
	started = time.Now()
	hinst, _, _ := pGetModuleHandleW.Call(0)
	cls, _ := syscall.UTF16PtrFromString("EclecticDesignsSaver")
	title, _ := syscall.UTF16PtrFromString("Eclectic Designs")
	arrow, _, _ := pLoadCursorW.Call(0, 32512)
	wc := wndClassEx{Style: csOWNDC, WndProc: syscall.NewCallback(wndProc), Instance: hinst, Cursor: arrow, ClassName: cls}
	wc.CbSize = uint32(unsafe.Sizeof(wc))
	pRegisterClassExW.Call(uintptr(unsafe.Pointer(&wc)))

	var hwnd uintptr
	var vs []view
	switch mode {
	case "s":
		vx, _, _ := pGetSystemMetrics.Call(76)
		vy, _, _ := pGetSystemMetrics.Call(77)
		vw, _, _ := pGetSystemMetrics.Call(78)
		vh, _, _ := pGetSystemMetrics.Call(79)
		x, y, w, h := int(int32(vx)), int(int32(vy)), int(int32(vw)), int(int32(vh))
		var mons []rect
		cb := syscall.NewCallback(func(hmon, hdc, lprc, data uintptr) uintptr {
			mons = append(mons, *(*rect)(unsafe.Pointer(lprc)))
			return 1
		})
		pEnumDisplayMonitors.Call(0, 0, cb, 0)
		for _, m := range mons {
			mw, mh := int(m.Right-m.Left), int(m.Bottom-m.Top)
			vs = append(vs, view{int(m.Left) - x, h - (int(m.Bottom) - y), mw, mh})
		}
		if len(vs) == 0 {
			vs = []view{{0, 0, w, h}}
		}
		winW, winH = w, h
		hwnd, _, _ = pCreateWindowExW.Call(wsEXTOPMOST, uintptr(unsafe.Pointer(cls)), uintptr(unsafe.Pointer(title)),
			wsPOPUP|wsVISIBLE, uintptr(x), uintptr(y), uintptr(w), uintptr(h), 0, 0, hinst, 0)
		pSetForegroundWindow.Call(hwnd)
	case "p":
		var rc rect
		pGetClientRect.Call(parent, uintptr(unsafe.Pointer(&rc)))
		winW, winH = int(rc.Right), int(rc.Bottom)
		hwnd, _, _ = pCreateWindowExW.Call(0, uintptr(unsafe.Pointer(cls)), uintptr(unsafe.Pointer(title)),
			wsCHILD|wsVISIBLE, 0, 0, uintptr(winW), uintptr(winH), parent, 0, hinst, 0)
		vs = []view{{0, 0, winW, winH}}
	default: // "w": windowed test mode
		hwnd, _, _ = pCreateWindowExW.Call(0, uintptr(unsafe.Pointer(cls)), uintptr(unsafe.Pointer(title)),
			wsOVERLAPPEDWIN|wsVISIBLE, cwUSEDEFAULT, cwUSEDEFAULT, 1296, 580, 0, 0, hinst, 0)
		var rc rect
		pGetClientRect.Call(hwnd, uintptr(unsafe.Pointer(&rc)))
		winW, winH = int(rc.Right), int(rc.Bottom)
		vs = []view{{0, 0, winW, winH}}
	}
	if hwnd == 0 {
		fail("Could not create the screensaver window.")
	}
	sized = false

	hdc, _, _ := pGetDC.Call(hwnd)
	pfd := pixelFormatDescriptor{Version: 1, Flags: 0x4 | 0x20 | 0x1, ColorBits: 32, AlphaBits: 8, DepthBits: 24}
	pfd.Size = uint16(unsafe.Sizeof(pfd))
	pf, _, _ := pChoosePixelFormat.Call(hdc, uintptr(unsafe.Pointer(&pfd)))
	if pf == 0 {
		fail("No OpenGL pixel format available.")
	}
	pSetPixelFormat.Call(hdc, pf, uintptr(unsafe.Pointer(&pfd)))
	ctx, _, _ := pWglCreateContext.Call(hdc)
	if ctx == 0 {
		fail("Could not create an OpenGL context. Please update your graphics driver.")
	}
	pWglMakeCurrent.Call(hdc, ctx)
	initGL(vs)

	var m msgT
	for !quit {
		for {
			r, _, _ := pPeekMessageW.Call(uintptr(unsafe.Pointer(&m)), 0, 0, 0, 1)
			if r == 0 {
				break
			}
			if m.Message == wmQUIT {
				quit = true
				break
			}
			pTranslateMessage.Call(uintptr(unsafe.Pointer(&m)))
			pDispatchMessageW.Call(uintptr(unsafe.Pointer(&m)))
		}
		if quit {
			break
		}
		if mode == "p" {
			if ok, _, _ := pIsWindow.Call(parent); ok == 0 {
				break
			}
		}
		if sized && mode == "w" && winW > 0 && winH > 0 {
			sized = false
			setupViews([]view{{0, 0, winW, winH}})
		}
		if render(winW, winH) {
			pSwapBuffers.Call(hdc)
		} else {
			time.Sleep(3 * time.Millisecond)
		}
	}
}

func parseArgs() (string, uintptr) {
	args := os.Args[1:]
	if len(args) == 0 {
		return "c", 0
	}
	a := strings.ToLower(args[0])
	if len(a) < 2 || (a[0] != '/' && a[0] != '-') {
		return "c", 0
	}
	flag, rest := a[1:2], ""
	if len(a) > 3 && a[2] == ':' {
		rest = a[3:]
	}
	if rest == "" && len(args) > 1 {
		rest = args[1]
	}
	h, _ := strconv.ParseUint(strings.TrimSpace(rest), 10, 64)
	switch flag {
	case "s":
		return "s", 0
	case "p", "l":
		if h == 0 {
			return "x", 0
		}
		return "p", uintptr(h)
	case "w":
		return "w", 0
	case "c":
		return "c", uintptr(h)
	}
	return "c", 0
}
