// Platform-independent parts of the Windows build: settings, lettering, edge numbers, shots.
package main

import (
	"fmt"
	"math"
	"math/rand"
	"strings"
)

// ======================= settings (same as the HTML version) =======================
const (
	shotMin      = 1.9
	shotMax      = 2.8
	filmFPS      = 24
	strobeChance = 0.3
	letterbox    = true // 2.39:1 frame; false = fill the screen
	renderScale  = 0.6
	titleText    = "ECLECTIC DESIGNS"
	titleScene   = 7 // the frosted blue field
	titleWidth   = 0.62
	titleSlant   = 0.25
	titleInvert  = false
	titleWiggle  = 1.0
	numScenes    = 13
)

var titleColor = [3]float32{0.84, 0.93, 1.0}
var titleHalo = [3]float32{0.22, 0.42, 1.0}

// ====================================================================================

type point struct{ X, Y int32 }
type rect struct{ Left, Top, Right, Bottom int32 }
type msgT struct {
	Hwnd    uintptr
	Message uint32
	WParam  uintptr
	LParam  uintptr
	Time    uint32
	Pt      point
	Private uint32
}
type wndClassEx struct {
	CbSize     uint32
	Style      uint32
	WndProc    uintptr
	ClsExtra   int32
	WndExtra   int32
	Instance   uintptr
	Icon       uintptr
	Cursor     uintptr
	Background uintptr
	MenuName   *uint16
	ClassName  *uint16
	IconSm     uintptr
}
type pixelFormatDescriptor struct {
	Size                                                   uint16
	Version                                                uint16
	Flags                                                  uint32
	PixelType, ColorBits, RedBits, RedShift, GreenBits     byte
	GreenShift, BlueBits, BlueShift, AlphaBits, AlphaShift byte
	AccumBits, AccumRedBits, AccumGreenBits, AccumBlueBits byte
	AccumAlphaBits, DepthBits, StencilBits, AuxBuffers     byte
	LayerType, Reserved                                    byte
	LayerMask, VisibleMask, DamageMask                     uint32
}

// ======================= title lettering (code-drawn) =======================
type glyph struct {
	w float32
	o [8]float32
	s [][8]float32
}

const st, br = float32(0.34), float32(0.26)

var glyphs = map[rune]glyph{
	'A': {1, [8]float32{0, 0, 1, 1, .4, 0, 0, 0}, [][8]float32{{st, -.1, 1 - st, .3}, {st, .48, 1 - st, 1 - br, .12, 0, 0, 0}}},
	'B': {1, [8]float32{0, 0, 1, 1, 0, .3, .3, 0}, [][8]float32{{st, .6, 1 - st, 1 - br, 0, .08, 0, 0}, {st, br, 1 - st, .42, 0, .06, .06, 0}, {.78, .44, 1.1, .58}}},
	'C': {.92, [8]float32{0, 0, .92, 1, .32, 0, 0, .32}, [][8]float32{{st, br, 1.05, 1 - br, .06, 0, 0, .06}}},
	'D': {1, [8]float32{0, 0, 1, 1, 0, .4, .3, 0}, [][8]float32{{st, br, 1 - st, 1 - br, 0, .12, .08, 0}}},
	'E': {.9, [8]float32{0, 0, .9, 1}, [][8]float32{{st, .61, 1, 1 - br}, {st, br, 1, .39}, {.68, .38, 1, .62}}},
	'F': {.88, [8]float32{0, 0, .88, 1}, [][8]float32{{st, .61, 1, 1 - br}, {st, -.1, 1, .39}, {.66, .38, 1, .62}}},
	'G': {1, [8]float32{0, 0, 1, 1, .32, 0, .28, .32}, [][8]float32{{st, .57, 1.1, 1 - br, .06, 0, 0, 0}, {st, br, 1 - st, .37, 0, 0, 0, .06}, {st, .36, .5, .58}}},
	'H': {1, [8]float32{0, 0, 1, 1}, [][8]float32{{st, .62, 1 - st, 1.1}, {st, -.1, 1 - st, .38}}},
	'I': {.3, [8]float32{0, 0, .3, 1}, nil},
	'L': {.84, [8]float32{0, 0, .84, 1}, [][8]float32{{st, br, 1, 1.1}}},
	'M': {1.3, [8]float32{0, 0, 1.3, 1, 0, .35, 0, 0}, [][8]float32{{st, -.1, .5, 1 - br, 0, .1, 0, 0}, {.8, -.1, 1.3 - st, 1 - br, 0, .1, 0, 0}}},
	'N': {1, [8]float32{0, 0, 1, 1, 0, .4, 0, 0}, [][8]float32{{st, -.1, 1 - st, 1 - br, 0, .12, 0, 0}}},
	'O': {1, [8]float32{0, 0, 1, 1, .32, .32, .32, .32}, [][8]float32{{st, br, 1 - st, 1 - br, .08, .08, .08, .08}}},
	'P': {.96, [8]float32{0, 0, .96, 1, 0, .34, .2, 0}, [][8]float32{{st, .56, .96 - st, 1 - br, 0, .08, .05, 0}, {st, -.1, 1.1, .36}}},
	'R': {.96, [8]float32{0, 0, .96, 1, 0, .4, 0, 0}, [][8]float32{{st, -.1, 1.1, 1 - br}, {.6, -.1, 1.1, .62}}},
	'S': {.94, [8]float32{0, 0, .94, 1, .3, 0, .3, 0}, [][8]float32{{st, .61, 1.05, 1 - br, .05, 0, 0, 0}, {-.1, br, .94 - st, .39, 0, 0, .05, 0}}},
	'T': {.96, [8]float32{0, 0, .96, 1}, [][8]float32{{-.1, -.1, .33, 1 - br}, {.63, -.1, 1.1, 1 - br}}},
	'U': {1, [8]float32{0, 0, 1, 1, 0, 0, .4, .4}, [][8]float32{{st, br, 1 - st, 1.1, 0, 0, .12, .12}}},
	'V': {1, [8]float32{0, 0, 1, 1, 0, 0, .5, 0}, [][8]float32{{st, .3, 1 - st, 1.1, 0, 0, .2, 0}}},
	'W': {1.3, [8]float32{0, 0, 1.3, 1, 0, 0, .35, .35}, [][8]float32{{st, br, .5, 1.1, 0, 0, .1, 0}, {.8, br, 1.3 - st, 1.1, 0, 0, .1, 0}}},
	'X': {1, [8]float32{0, 0, 1, 1}, [][8]float32{{st, .62, 1 - st, 1.1}, {st, -.1, 1 - st, .38}, {-.1, .38, .12, .62}, {.88, .38, 1.1, .62}}},
	'Y': {1, [8]float32{0, 0, 1, 1, 0, 0, .3, 0}, [][8]float32{{st, .5, 1 - st, 1.1, 0, 0, .12, 0}, {-.1, -.1, .7, .32}}},
	'Z': {.94, [8]float32{0, 0, .94, 1}, [][8]float32{{-.1, .61, .94 - st, 1 - br}, {st, br, 1.05, .39}}},
}

func f32(v float64) float32 { return float32(v) }
func clamp(v, a, b float32) float32 {
	if v < a {
		return a
	}
	if v > b {
		return b
	}
	return v
}
func fmax(a, b float32) float32 {
	if a > b {
		return a
	}
	return b
}
func fmin(a, b float32) float32 {
	if a < b {
		return a
	}
	return b
}

func sdRRect(px, py float32, r [8]float32) float32 {
	cx, cy := (r[0]+r[2])*.5, (r[1]+r[3])*.5
	hx, hy := (r[2]-r[0])*.5, (r[3]-r[1])*.5
	var rad float32
	if px > cx {
		if py > cy {
			rad = r[5]
		} else {
			rad = r[6]
		}
	} else {
		if py > cy {
			rad = r[4]
		} else {
			rad = r[7]
		}
	}
	if m := fmin(hx, hy); rad > m {
		rad = m
	}
	qx := f32(math.Abs(float64(px-cx))) - hx + rad
	qy := f32(math.Abs(float64(py-cy))) - hy + rad
	ox, oy := fmax(qx, 0), fmax(qy, 0)
	return f32(math.Sqrt(float64(ox*ox+oy*oy))) + fmin(fmax(qx, qy), 0) - rad
}

type placed struct {
	g glyph
	x float32
}

func buildTitle(bw, bh int) ([]byte, int, int) {
	w := bw
	if w > 2560 {
		w = 2560
	}
	h := int(math.Round(float64(bh) * float64(w) / float64(bw)))
	if h < 2 {
		h = 2
	}
	const gap, space, k = float32(.13), float32(.5), float32(titleSlant)
	var pl []placed
	var x float32
	runes := []rune(strings.ToUpper(titleText))
	for i, ch := range runes {
		if g, ok := glyphs[ch]; ok {
			pl = append(pl, placed{g, x})
			x += g.w
		} else {
			x += space
		}
		if i+1 < len(runes) {
			x += gap
		}
	}
	total := x + k
	sc := fmin(titleWidth*float32(w)/total, float32(h)*.2)
	ox := (float32(w) - total*sc) / 2
	by := f32(math.Round(float64(float32(h)/2 + sc/2)))
	cut := [8]float32{-2, 1 - br - .055, total + 2, 1 - br}
	cov := func(xf, yf float32) float32 {
		gy := (by - yf) / sc
		gx := (xf-ox)/sc - k*gy
		d := float32(1e9)
		for _, p := range pl {
			lx := gx - p.x
			if lx < -.3 || lx > p.g.w+.3 {
				continue
			}
			dg := sdRRect(lx, gy, p.g.o)
			for _, s := range p.g.s {
				dg = fmax(dg, -sdRRect(lx, gy, s))
			}
			d = fmin(d, dg)
		}
		d = fmax(d, -sdRRect(gx, gy, cut))
		return clamp(.5-d*sc, 0, 1)
	}
	buf := make([]byte, w*h*4)
	for i := 3; i < len(buf); i += 4 {
		buf[i] = 255
	}
	P := sc / 12.5
	y0 := by - sc - P
	nb := int(math.Ceil(float64((by+P-y0)/P))) + 1
	jx := make([]float32, nb)
	seed := int64(7)
	for b := range jx {
		seed = (seed * 16807) % 2147483647
		jx[b] = (float32(seed)/2147483647 - .5) * sc * .035
	}
	for py := 0; py < h; py++ {
		yc := float32(py) + .5
		b := int(math.Floor(float64((yc - y0) / P)))
		if b < 0 || b >= nb || y0+float32(b)*P >= by+P {
			continue
		}
		var dark float32
		for kk := b - 1; kk <= b+1; kk++ {
			ys := f32(math.Round(float64(y0 + float32(kk)*P + P*.62)))
			ye := ys + fmax(1, P*.24)
			if ov := fmin(float32(py)+1, ye) - fmax(float32(py), ys); ov > 0 {
				dark += ov
			}
		}
		dark = clamp(dark, 0, 1)
		for px := 0; px < w; px++ {
			c := cov(float32(px)+.5-jx[b], yc) * (1 - dark)
			v := byte(math.Round(float64(c * 255)))
			i := (py*w + px) * 4
			buf[i], buf[i+1], buf[i+2] = v, v, v
		}
	}
	return buf, w, h
}

// ======================= film-edge numbers =======================
var nan = f32(math.NaN())
var digits = [10][]float32{
	{0, 1, 1, 0, 3, 0, 4, 1, 4, 6, 3, 7, 1, 7, 0, 6, 0, 1},
	{1, 1.2, 2.5, 0, 2.5, 7},
	{0, 1, 1, 0, 3, 0, 4, 1, 4, 2.5, 0, 7, 4, 7},
	{0, 1, 1, 0, 3, 0, 4, 1, 4, 2.5, 3, 3.5, 1.5, 3.5, nan, 3, 3.5, 4, 4.5, 4, 6, 3, 7, 1, 7, 0, 6},
	{3, 7, 3, 0, 0, 5, 4, 5},
	{4, 0, .5, 0, 0, 3.3, 3, 3, 4, 4, 4, 6, 3, 7, 1, 7, 0, 6},
	{3.5, 0, 1, 0, 0, 1.5, 0, 6, 1, 7, 3, 7, 4, 6, 4, 4.2, 3, 3.3, 1, 3.3, 0, 4.2},
	{0, 0, 4, 0, 1.5, 7},
	{1, 3.5, 0, 2.5, 0, 1, 1, 0, 3, 0, 4, 1, 4, 2.5, 3, 3.5, 1, 3.5, 0, 4.5, 0, 6, 1, 7, 3, 7, 4, 6, 4, 4.5, 3, 3.5},
	{4, 2.8, 3, 3.7, 1, 3.7, 0, 2.8, 0, 1, 1, 0, 3, 0, 4, 1, 4, 6, 3, 7, .5, 7},
}

func segDist(px, py, ax, ay, bx, by float32) float32 {
	vx, vy, wx, wy := bx-ax, by-ay, px-ax, py-ay
	t := clamp((wx*vx+wy*vy)/(vx*vx+vy*vy+1e-9), 0, 1)
	dx, dy := wx-t*vx, wy-t*vy
	return f32(math.Sqrt(float64(dx*dx + dy*dy)))
}

func drawDigits(rgb []float32, W, H int, s string, x, base, fs float32, col [3]float32, alpha float32, over bool) {
	u, sw, adv := fs*.1, fs*.095, fs*.56
	for _, c := range s {
		if c < '0' || c > '9' {
			x += fs * .28
			continue
		}
		d := digits[c-'0']
		gx, top := x+fs*.06, base-7*u
		x0, x1 := int(math.Floor(float64(gx-sw))), int(math.Ceil(float64(gx+4*u+sw)))
		y0, y1 := int(math.Floor(float64(top-sw))), int(math.Ceil(float64(base+sw)))
		for py := y0; py <= y1; py++ {
			if py < 0 || py >= H {
				continue
			}
			for px := x0; px <= x1; px++ {
				if px < 0 || px >= W {
					continue
				}
				best := float32(1e9)
				for i := 0; i+3 < len(d); i += 2 {
					if d[i] != d[i] { // NaN separates strokes
						i--
						continue
					}
					if d[i+2] != d[i+2] {
						continue
					}
					best = fmin(best, segDist(float32(px)+.5, float32(py)+.5, gx+d[i]*u, top+d[i+1]*u, gx+d[i+2]*u, top+d[i+3]*u))
				}
				cv := clamp(sw/2-best+.5, 0, 1) * alpha
				i := (py*W + px) * 3
				for k := 0; k < 3; k++ {
					if over {
						rgb[i+k] += (col[k] - rgb[i+k]) * cv
					} else {
						rgb[i+k] = fmin(1, rgb[i+k]+col[k]*cv)
					}
				}
			}
		}
		x += adv
	}
}

// ======================= shots =======================
type shotT struct {
	id, cutFx, codes   int
	strobe             bool
	start, dur, toff   float64
	seed               [4]float32
	drift, expo, codeX float32
	top, bot, strip    string
}

var shot shotT
var haveShot bool
var recent = []int{-1, -1, -1, -1}

func newShot(T float64) {
	var id int
	for {
		id = rand.Intn(numScenes)
		ok := true
		for _, r := range recent {
			if r == id {
				ok = false
			}
		}
		if ok {
			break
		}
	}
	recent = append(recent[1:], id)
	R := rand.Float64
	fx := R()
	s := shotT{id: id, start: T, dur: shotMin + R()*(shotMax-shotMin), toff: R() * 50, strobe: R() < strobeChance}
	for i := range s.seed {
		s.seed[i] = float32(R())
	}
	switch {
	case fx < .2:
		s.cutFx = 1
	case fx < .5:
		s.cutFx = 2
	}
	s.drift, s.expo = float32((R()-.5)*.03), float32(.85+R()*.3)
	if R() < .45 {
		if R() < .7 {
			s.codes = 1
		} else {
			s.codes = 2
		}
	}
	n2 := func() int { return 40 + rand.Intn(10) }
	n3 := func() int { return 100 + rand.Intn(900) }
	s.top = fmt.Sprintf("%d %d         %d", n2(), n3(), n3()/10)
	s.bot = fmt.Sprintf("%d          %d      %d  %d", n3(), n2(), n2(), n2())
	s.strip = fmt.Sprintf("0%d7%d  0%d%d 0%d%d", n2(), n2(), n3(), n2(), n3(), n3())
	s.codeX = float32(.15 + R()*.3)
	shot, haveShot = s, true
}

func buildCodes(W, H int) []byte {
	rgb := make([]float32, W*H*3)
	fs := float32(H) * .065
	switch shot.codes {
	case 1:
		amber := [3]float32{1, .66, .16}
		drawDigits(rgb, W, H, shot.top, float32(W)*shot.codeX, fs*.45, fs, amber, .82, false)
		drawDigits(rgb, W, H, shot.bot, float32(W)*(shot.codeX+.08), float32(H)+fs*.4, fs, amber, .82, false)
	case 2:
		ys := int(math.Floor(float64(float32(H) - fs*.9*.55)))
		if ys < 0 {
			ys = 0
		}
		for y := ys; y < H; y++ {
			for x := 0; x < W; x++ {
				i := (y*W + x) * 3
				rgb[i], rgb[i+1], rgb[i+2] = .92*.85, .35*.85, .08*.85
			}
		}
		drawDigits(rgb, W, H, shot.strip, float32(W)*.27, float32(H)+fs*.45, fs*1.05, [3]float32{.47, .08, .02}, .9, true)
	}
	out := make([]byte, W*H*4)
	for i := 0; i < W*H; i++ {
		for k := 0; k < 3; k++ {
			out[i*4+k] = byte(math.Round(float64(clamp(rgb[i*3+k], 0, 1) * 255)))
		}
		out[i*4+3] = 255
	}
	return out
}

func letterboxed(w, h int) (int, int) {
	bw, bh := w, h
	if letterbox {
		const ar = 2.39
		if float64(bw)/float64(bh) > ar {
			bw = int(math.Round(float64(bh) * ar))
		} else {
			bh = int(math.Round(float64(bw) / ar))
		}
	}
	if bw < 2 {
		bw = 2
	}
	if bh < 2 {
		bh = 2
	}
	return bw, bh
}
