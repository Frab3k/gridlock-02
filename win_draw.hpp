#pragma once
#include <cairo/cairo-win32.h>
#include <cstring>
#undef near
#undef far
#undef small
#undef interface
#undef ERROR

// Keep the game's bottom-left origin and convert masks to a single channel.
struct CGPoint { double x, y; };
struct CGSize { double width, height; };
struct CGRect { CGPoint origin; CGSize size; };
static CGRect CGRectMake(double x,double y,double w,double h) { return {{x,y},{w,h}}; }
using CGContextRef = cairo_t *;
using CGColorSpaceRef = bool;
static bool CGColorSpaceCreateDeviceGray() { return true; }
static bool CGColorSpaceCreateDeviceRGB() { return false; }
static void CGColorSpaceRelease(bool) {}
enum { kCGImageAlphaNone, kCGImageAlphaPremultipliedLast };
static cairo_user_data_key_t maskKey;
static cairo_t *CGBitmapContextCreate(unsigned char *dst,int w,int h,int,int stride,bool mask,int) {
  auto surface = mask ? cairo_image_surface_create(CAIRO_FORMAT_ARGB32,w,h)
                      : cairo_image_surface_create_for_data(dst,CAIRO_FORMAT_ARGB32,w,h,stride);
  auto g = cairo_create(surface);
  cairo_surface_destroy(surface);
  if (mask) cairo_set_user_data(g,&maskKey,dst,nullptr);
  cairo_translate(g,0,h);
  cairo_scale(g,1,-1);
  return g;
}
static void CGContextRelease(cairo_t *g) {
  if (auto dst = static_cast<unsigned char *>(cairo_get_user_data(g,&maskKey))) {
    auto s = cairo_get_target(g);
    cairo_surface_flush(s);
    auto src = cairo_image_surface_get_data(s);
    int n = cairo_image_surface_get_width(s)*cairo_image_surface_get_height(s);
    for (int i=0;i<n;++i) dst[i]=src[4*i+2];
  }
  cairo_destroy(g);
}
#define CGContextSaveGState cairo_save
#define CGContextRestoreGState cairo_restore
#define CGContextTranslateCTM cairo_translate
#define CGContextScaleCTM cairo_scale
#define CGContextRotateCTM cairo_rotate
#define CGContextSetLineWidth cairo_set_line_width
#define CGContextSetRGBFillColor cairo_set_source_rgba
#define CGContextSetRGBStrokeColor cairo_set_source_rgba
#define CGContextMoveToPoint cairo_move_to
#define CGContextAddLineToPoint cairo_line_to
#define CGContextClosePath cairo_close_path
#define CGContextFillPath cairo_fill
#define CGContextStrokePath cairo_stroke
#define CGContextSetLineCap cairo_set_line_cap
#define CGContextSetLineJoin cairo_set_line_join
#define kCGLineCapRound CAIRO_LINE_CAP_ROUND
#define kCGLineJoinRound CAIRO_LINE_JOIN_ROUND
#define CGContextSetBlendMode cairo_set_operator
#define kCGBlendModeClear CAIRO_OPERATOR_CLEAR
static void CGContextSetGrayFillColor(cairo_t *g,double v,double a) { cairo_set_source_rgba(g,v,v,v,a); }
static void rectPath(cairo_t *g,CGRect r) { cairo_rectangle(g,r.origin.x,r.origin.y,r.size.width,r.size.height); }
static void CGContextFillRect(cairo_t *g,CGRect r) { rectPath(g,r); cairo_fill(g); }
static void CGContextStrokeRect(cairo_t *g,CGRect r) { rectPath(g,r); cairo_stroke(g); }
static void CGContextClipToRect(cairo_t *g,CGRect r) { rectPath(g,r); cairo_clip(g); }
static void CGContextClearRect(cairo_t *g,CGRect r) {
  cairo_save(g); cairo_set_operator(g,CAIRO_OPERATOR_CLEAR); CGContextFillRect(g,r); cairo_restore(g);
}
static void ellipsePath(cairo_t *g,CGRect r) {
  double x=r.size.width/2,y=r.size.height/2;
  if (!x || !y) return;
  cairo_save(g); cairo_translate(g,r.origin.x+x,r.origin.y+y); cairo_scale(g,x,y);
  cairo_arc(g,0,0,1,0,6.28318530718); cairo_restore(g);
}
static void CGContextFillEllipseInRect(cairo_t *g,CGRect r) { ellipsePath(g,r); cairo_fill(g); }
static void CGContextStrokeEllipseInRect(cairo_t *g,CGRect r) { ellipsePath(g,r); cairo_stroke(g); }
static void CGContextAddQuadCurveToPoint(cairo_t *g,double u,double v,double x,double y) {
  double a,b;
  cairo_get_current_point(g,&a,&b);
  cairo_curve_to(g,(a+2*u)/3,(b+2*v)/3,(x+2*u)/3,(y+2*v)/3,x,y);
}

// Use installed Windows fonts. Each worker draws with its own Cairo context.
using CFStringRef = const char *;
constexpr int kCFStringEncodingUTF8=0, kCTFontOrientationHorizontal=0;
static const char *CFStringCreateWithCString(void *,const char *s,int) { return s; }
static void CFRelease(const char *) {}
struct WinFont {
  cairo_font_face_t *face;
  double size;
  WinFont(const char *name,double px): size(px) {
    LOGFONTW lf{};
    lf.lfWeight=FW_BOLD;
    lf.lfCharSet=DEFAULT_CHARSET;
    const wchar_t *family = strstr(name,"Menlo") ? L"Consolas" :
        strstr(name,"Marker") || strstr(name,"Chalk") ? L"Comic Sans MS" :
        strstr(name,"Brush") ? L"Segoe Script" :
        strstr(name,"Rockwell") || strstr(name,"Copper") ? L"Georgia" :
        strstr(name,"Condensed") || strstr(name,"Impact") ? L"Impact" : L"Arial";
    wcscpy(lf.lfFaceName,family);
    face=cairo_win32_font_face_create_for_logfontw(&lf);
  }
  ~WinFont(){ cairo_font_face_destroy(face); }
  void set(cairo_t *g) const { cairo_set_font_face(g,face); cairo_set_font_size(g,size); }
  cairo_text_extents_t measure(const char *s) const {
    auto surf=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,1,1);
    auto g=cairo_create(surf);
    set(g);
    cairo_text_extents_t e{};
    cairo_text_extents(g,s,&e);
    cairo_destroy(g); cairo_surface_destroy(surf);
    return e;
  }
};
using CTFontRef=WinFont *;
using UniChar=unsigned short;
struct CGGlyph { char text[4]; cairo_text_extents_t e; };
static WinFont *CTFontCreateWithName(const char *name,double size,void *) { return new WinFont(name,size); }
static void CFRelease(WinFont *f) { delete f; }
static double CTFontGetCapHeight(WinFont *f) { return f->measure("H").height; }
static void CTFontGetGlyphsForCharacters(WinFont *f,UniChar *u,CGGlyph *g,int) {
  const int c=*u; int n=0;                                          // UTF-8, as cairo wants it
  if(c<0x80) g->text[n++]=char(c);
  else if(c<0x800) g->text[n++]=char(0xc0|c>>6),g->text[n++]=char(0x80|(c&63));
  else g->text[n++]=char(0xe0|c>>12),g->text[n++]=char(0x80|(c>>6&63)),g->text[n++]=char(0x80|(c&63));
  g->text[n]=0; g->e=f->measure(g->text);
}
static void CTFontGetBoundingRectsForGlyphs(WinFont *,int,CGGlyph *g,CGRect *r,int) {
  auto e=g->e; *r=CGRectMake(e.x_bearing,-e.y_bearing-e.height,e.width,e.height);
}
static void CTFontGetAdvancesForGlyphs(WinFont *,int,CGGlyph *g,CGSize *s,int) { *s={g->e.x_advance,0}; }
static void CTFontDrawGlyphs(WinFont *f,const CGGlyph *ch,const CGPoint *p,int,cairo_t *g) {
  cairo_save(g); cairo_translate(g,p->x,p->y); cairo_scale(g,1,-1); f->set(g);
  cairo_move_to(g,0,0); cairo_show_text(g,ch->text); cairo_new_path(g); cairo_restore(g);
}
static void winText(cairo_t *g,const char *s,const char *name,float size,float x,float y,
                    unsigned color,float limit,int align,unsigned edge,float outline,float rot) {
  if (size<=0 || limit<=0 || !*s) return;
  WinFont f(name,size);
  auto width=f.measure(s).x_advance;
  if (width>limit) { f.size*=limit/width; width=f.measure(s).x_advance; }
  cairo_save(g); cairo_translate(g,x,y); cairo_rotate(g,rot); cairo_scale(g,1,-1); f.set(g);
  cairo_move_to(g,align<0 ? 0 : align>0 ? -width : -width/2,f.measure("H").height/2);
  cairo_text_path(g,s);
  auto ink=[&](unsigned c){cairo_set_source_rgb(g,(c>>16&255)/255.,(c>>8&255)/255.,(c&255)/255.);};
  if (outline>0) {
    ink(edge); cairo_set_line_width(g,outline); cairo_set_line_join(g,CAIRO_LINE_JOIN_ROUND); cairo_stroke_preserve(g);
  }
  ink(color); cairo_fill(g); cairo_restore(g);
}
#undef FAR
