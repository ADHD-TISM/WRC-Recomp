#version 450
// the FXAA present filter, as gs_gl.c xfs_src: edges found by brightness are blurred along their direction
layout(set=0, binding=0) uniform sampler2D u_tex;
layout(location=0) in vec2 v_uv;
layout(location=0) out vec4 o;
layout(push_constant) uniform P { vec4 dst; vec4 src; } pc;   // as quad.vert: src is the picture in u_tex
// a texel of the picture: never one of the image around it
vec3 tap(vec2 p) {
  vec2 half_px = 0.5 / vec2(textureSize(u_tex, 0));
  return textureLod(u_tex, clamp(p, min(pc.src.xy, pc.src.zw) + half_px, max(pc.src.xy, pc.src.zw) - half_px), 0.0).rgb;
}
// FXAA of the game's own pixel at c (a texel centre); px is one texel
vec3 fxaa(vec2 c, vec2 px) {
  vec3 m = tap(c);
  const vec3 w = vec3(0.299, 0.587, 0.114);
  float lm = dot(m, w);
  float nw = dot(tap(c + px * vec2(-0.5, -0.5)), w);
  float ne = dot(tap(c + px * vec2( 0.5, -0.5)), w);
  float sw = dot(tap(c + px * vec2(-0.5,  0.5)), w);
  float se = dot(tap(c + px * vec2( 0.5,  0.5)), w);
  float lo = min(lm, min(min(nw, ne), min(sw, se))), hi = max(lm, max(max(nw, ne), max(sw, se)));
  if (hi - lo < max(0.0312, hi * 0.125)) return m;
  vec2 d = vec2((sw + se) - (nw + ne), (nw + sw) - (ne + se));
  float least = max((nw + ne + sw + se) * 0.03125, 0.0078125);
  d = clamp(d / (min(abs(d.x), abs(d.y)) + least), -8.0, 8.0) * px;
  vec3 a = 0.5 * (tap(c - d / 6.0) + tap(c + d / 6.0));
  vec3 b = 0.5 * a + 0.25 * (tap(c - d * 0.5) + tap(c + d * 0.5));
  float lb = dot(b, w);
  return lb < lo || lb > hi ? a : b;
}
void main() {
  vec2 ts = vec2(textureSize(u_tex, 0));
  vec2 fp = max(abs(vec2(dFdx(v_uv.x), dFdy(v_uv.y))), abs(vec2(dFdy(v_uv.x), dFdx(v_uv.y)))) * ts;
  if (max(fp.x, fp.y) > 1.5) {   /* shrunk into the window: the average smooths the edges already */
    ivec2 n = ivec2(clamp(ceil(fp / 2.0), vec2(1.0), vec2(8.0)));
    vec2 st = fp / ts / vec2(n);
    vec2 base = v_uv - 0.5 * fp / ts + 0.5 * st;
    if (n == ivec2(1)) base = v_uv;
    vec3 acc = vec3(0.0);
    for (int y = 0; y < n.y; y++) for (int x = 0; x < n.x; x++) acc += textureLod(u_tex, base + st * vec2(x, y), 0.0).rgb;
    o = vec4(acc / float(n.x * n.y), 1.0);
    return;
  }
  // enlarge bilinearly from the 4 filtered game pixels around this window pixel
  vec2 px = 1.0 / ts, t = v_uv * ts - 0.5, f = fract(t), c = (floor(t) + 0.5) * px;
  vec3 top = mix(fxaa(c, px), fxaa(c + vec2(px.x, 0.0), px), f.x);
  vec3 bot = mix(fxaa(c + vec2(0.0, px.y), px), fxaa(c + px, px), f.x);
  o = vec4(mix(top, bot, f.y), 1.0);
}
