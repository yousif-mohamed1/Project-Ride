// What the graphics card works out for every point and every pixel. Formulas for light on
// surfaces, tone mapping and glare: "Real-Time Rendering", chapters 7, 8 and 10. Rays: chapter 26.

struct Look { float3 color; float roughness; float3 glow; float metalness; float opacity; int picture; int roughPicture; int plain; float mirror; float fog; float coat; float inColor; int road; int flat; int surface; float bump; };
struct Copy { float4 x, y, z; float3 color; float drift; };        // rows of the move, then colour
struct Lamp { float3 at; float range; float3 color; float decay; float3 along; float wide; float size, close, spare; float narrow; };

cbuffer Draw : register(b0) { uint firstCopy; uint look; float2 pixelSize; float onlyBright; float unusedNumber; };
cbuffer Frame : register(b1) {
  row_major float4x4 toView, toScreen, fromScreen;      // world -> camera -> screen, and screen -> camera
  float3 eye; float fogDensity;
  float3 fogColor; float mirrorTurn;
  float3 skyLight; float clouds;                        // how far the clouds have drifted
  float3 groundLight; int lampCount;
  float3 overhead; int nightPicture;
  float3 movement; int softNightPicture;                // for the motion blur, seen from the camera
  float2 screen; float glareStrength; float compass;
  float drops, rain, day, lens;                         // drops: 0..1, again and again, the age of the rings. rain: 1 = it rains
  float seconds, mood; float2 unusedNumbers;            // day: 1 = a grey day, 0 = night. lens: 1 = seen by a camera on the helmet
                                                        // mood, by day: 0 = plain, 1 = gloomy, 2 = dusk
  Lamp lamps[48];
};
StructuredBuffer<Copy> copies : register(t0, space1);
StructuredBuffer<Look> looks : register(t1, space1);
#ifdef RAYS
struct Thing { uint firstCorner; int firstPoint; uint look, copy; };   // firstPoint -1: a band along the road
struct Vertex { float3 at, normal; float2 uv; };
RaytracingAccelerationStructure world : register(t2, space1);
StructuredBuffer<Thing> things : register(t3, space1);
StructuredBuffer<Vertex> points : register(t4, space1);
StructuredBuffer<uint> corners : register(t5, space1);
StructuredBuffer<Vertex> bandPoints : register(t6, space1);
StructuredBuffer<uint> bandCorners : register(t7, space1);
#endif
Texture2DMS<float> depths : register(t0, space2);
Texture2D pictures[] : register(t0, space0);
SamplerState repeated : register(s0);
SamplerState smooth : register(s1);
SamplerState exact : register(s2);

#define ROOT "RootFlags(ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT), RootConstants(b0, num32BitConstants = 6), CBV(b1)," \
  "SRV(t0, space = 1), SRV(t1, space = 1), DescriptorTable(SRV(t0, space = 0, numDescriptors = unbounded, flags = DESCRIPTORS_VOLATILE), visibility = SHADER_VISIBILITY_PIXEL)," \
  "DescriptorTable(SRV(t0, space = 2, flags = DESCRIPTORS_VOLATILE), visibility = SHADER_VISIBILITY_PIXEL)," \
  "SRV(t2, space = 1), SRV(t3, space = 1), SRV(t4, space = 1), SRV(t5, space = 1), SRV(t6, space = 1), SRV(t7, space = 1)," \
  "StaticSampler(s0, filter = FILTER_ANISOTROPIC, maxAnisotropy = 16)," \
  "StaticSampler(s1, filter = FILTER_MIN_MAG_MIP_LINEAR, addressU = TEXTURE_ADDRESS_CLAMP, addressV = TEXTURE_ADDRESS_CLAMP)," \
  "StaticSampler(s2, filter = FILTER_MIN_MAG_MIP_POINT, addressU = TEXTURE_ADDRESS_CLAMP, addressV = TEXTURE_ADDRESS_CLAMP)"

static const float PI = 3.14159265;

struct Point {
  float4 screen : SV_Position;
  float3 at : AT;
  float3 normal : NORMAL;
  float2 uv : UV;
  float3 color : COLOR;
  nointerpolation float drift : DRIFT;
  float shade : SHADE;                                                 // 1 = open, 0 = deep in a fold. Models bring it as the length of their normals
};

[RootSignature(ROOT)]
Point shapeVertex(float3 at : AT, float3 normal : NORMAL, float2 uv : UV, uint number : SV_InstanceID) {
  const Copy copy = copies[firstCopy + number];
  Point p;
  p.at = float3(dot(copy.x, float4(at, 1)), dot(copy.y, float4(at, 1)), dot(copy.z, float4(at, 1)));
  if (looks[look].road == 4 && at.y > 0) {                             // leaves and stalks move in the wind, the top most of all
    const float gust = sin(seconds * 1.7 + copy.color.r * 40) + 0.5 * sin(seconds * 4.1 + copy.color.g * 70 + at.x * 1.5);
    p.at.xz += float2(0.7, 0.4) * gust * min(0.0016 * at.y * at.y, 0.05 * at.y);
  }
  // Normals turn with the sides they stand on, also on a stretched shape.
  p.normal = float3(dot(cross(copy.y.xyz, copy.z.xyz), normal), dot(cross(copy.z.xyz, copy.x.xyz), normal), dot(cross(copy.x.xyz, copy.y.xyz), normal));
  p.screen = mul(toScreen, mul(toView, float4(p.at, 1)));
  p.uv = uv;
  p.color = copy.color * (looks[look].inColor > 0 ? normal : 1);         // lines and sparks: the normal is their colour
  p.drift = copy.drift;
  p.shade = looks[look].inColor > 0 ? 1 : length(normal);
  return p;
}

// Light that shines from the direction "to" and reaches the eye from the direction "from".
float3 shine(float3 n, float3 from, float3 to, float3 diffuse, float3 f0, float roughness) {
  const float3 h = normalize(from + to);
  const float nl = saturate(dot(n, to)), nv = saturate(dot(n, from)), nh = saturate(dot(n, h)), vh = saturate(dot(from, h));
  const float a = roughness * roughness, a2 = a * a;
  const float d = a2 / (PI * pow(nh * nh * (a2 - 1) + 1, 2));
  const float v = 0.5 / max(nl * sqrt(a2 + (1 - a2) * nv * nv) + nv * sqrt(a2 + (1 - a2) * nl * nl), 1e-6);
  const float3 f = f0 + (1 - f0) * pow(1 - vh, 5);
  return nl * (diffuse / PI + d * v * f);
}

// The night that shiny things mirror. The lamps go over us from front to back as we ride.
float2 nightPlace(float3 d) {
  float s, c;
  sincos(mirrorTurn, s, c);
  d = float3(d.x, c * d.y + s * d.z, c * d.z - s * d.y);
  return float2(atan2(d.x, -d.z) / (2 * PI) + 0.5, acos(clamp(d.y, -1, 1)) / PI);
}

float fogAt(float3 at) {
  const float far = fogDensity * mul(toView, float4(at, 1)).z;
  return 1 - exp(-far * far);
}

// How much a surface like this mirrors, seen from the side where nv = 1 is straight on.
float3 mirrorPart(float3 f0, float roughness, float nv) {
  const float4 c = roughness * float4(-1, -0.0275, -0.572, 0.022) + float4(1, 0.0425, 1.04, -0.04);
  const float a = min(c.x * c.x, exp2(-9.28 * nv)) * c.x + c.y;
  const float2 part = float2(-1.04, 1.04) * a + c.zw;
  return f0 * part.x + part.y;
}

// Wet asphalt as a layered material (Lagarde, "Water drop 3b: physically based wet surfaces"). The tar is porous: it
// drinks water, and then light bounces around inside and comes out darker. On top lies a film of clear water that
// fills the gaps between the stones first. Only where it is deep enough does it make one smooth surface.
struct Wet {
  float shade;      // what is left of the colour of the dry road
  float cover;      // 0 = bare wet stones, 1 = closed water
  float roughness;  // of the top layer
};
static const float WATER = 0.02;       // what water mirrors straight on: it bends light by 1.33
static const float SOAKED = 0.36;      // the colour that porous tar keeps
Wet wetAsphalt(float stone, float puddle, float worn, float patchy, float across, float far) {
  Wet w;
  // The road is higher in the middle, so more water stands at its edges. Tyres press it out of their tracks.
  const float film = 0.20 + 0.34 * patchy - 0.16 * worn + 0.16 * across * across + 1.3 * puddle;
  w.cover = smoothstep(-0.16, 0.20, film - stone);
  w.shade = lerp(SOAKED, 0.62, smoothstep(0.25, 0.85, stone));             // hard stones drink less
  // Far away the stones are smaller than a pixel, but they still scatter the light.
  const float bare = 0.42, closed = lerp(0.17, 0.055, saturate(puddle * 1.4));
  w.roughness = lerp(bare, closed, w.cover) + 0.07 * saturate(far / 60) * (1 - puddle);
  return w;
}

float cloudy(float2 at) {                                              // smooth noise: 0..1
  const float2 cell = floor(at), f = at - cell, part = f * f * (3 - 2 * f);
  const float4 r = frac(sin(float4(dot(cell, float2(127.1, 311.7)), dot(cell + float2(1, 0), float2(127.1, 311.7)), dot(cell + float2(0, 1), float2(127.1, 311.7)), dot(cell + 1, float2(127.1, 311.7)))) * 43758.5453);
  return lerp(lerp(r.x, r.y, part.x), lerp(r.z, r.w, part.x), part.y);
}

float heap(float2 at, int count) {                                     // lumps on lumps on lumps, like clouds: 0..1
  float sum = 0, part = 0.52;
  for (int i = 0; i < count; i++) {
    sum += part * cloudy(at);
    at = float2(0.8 * at.x - 0.6 * at.y, 0.6 * at.x + 0.8 * at.y) * 2.07 + 11.3;
    part *= 0.5;
  }
  return sum;
}

// Where the sun is on a plain day and in the evening. The same as in scene.cpp.
float3 sunWay() { return mood > 2.5 ? float3(-0.48, 0.20, -0.854) : float3(0.50, 0.58, -0.64); }

// A heavy grey sky. The light comes through where the clouds are thin, and most of all low over the horizon.
// fine: false = for a dull mirror image, where nobody sees small clouds.
float3 greySky(float3 way, bool fine) {
  const float up = max(way.y, 0);
  float s, c;
  sincos(compass, s, c);
  const float2 at = float2(c * way.x - s * way.z, s * way.x + c * way.z) / (up + 0.2) * 0.85 + clouds * 3;
  const float fold = heap(at * 0.7 + 4, fine ? 3 : 1);
  const float thick = heap(at + 0.8 * fold, fine ? 5 : 2);
  const float belly = smoothstep(0.36, 0.68, thick), wide = heap(at * 0.45 + 20, fine ? 2 : 1);
  float3 color = lerp(float3(0.70, 0.745, 0.81), float3(0.17, 0.205, 0.255), saturate(belly * (0.5 + 0.8 * wide)));
  color *= 1 - 0.12 * rain;
  if (mood < 0.5 && rain < 0.5) {                                       // a plain day: blue between the clouds, and the sun
    const float gap = smoothstep(0.50, 0.30, thick + 0.25 * (wide - 0.5));
    color = lerp(color * 1.16, lerp(float3(0.42, 0.60, 0.86), float3(0.13, 0.30, 0.66), saturate(up * 1.4)), gap * 0.9);
    const float toSun = saturate(dot(float3(c * way.x - s * way.z, way.y, s * way.x + c * way.z), sunWay()));
    color += float3(1, 0.86, 0.66) * (0.35 * pow(toSun, 12) + (fine ? 3.5 * pow(toSun, 900) * (0.25 + gap) : 0));
    return lerp(fogColor * (1 + 0.35 * pow(toSun, 6) * float3(1, 0.9, 0.7)), color, smoothstep(0.0, 0.16, up));
  }
  if (mood > 2.5) {                                                     // evening: a golden horizon, and thin clouds lit from below
    const float toSun = saturate(dot(float3(c * way.x - s * way.z, way.y, s * way.x + c * way.z), sunWay()));
    const float3 clear = lerp(float3(1.02, 0.80, 0.60), float3(0.36, 0.48, 0.68), smoothstep(0.02, 0.62, up));
    const float3 lit = lerp(float3(0.62, 0.50, 0.47), float3(1.25, 0.86, 0.55), pow(toSun, 2));
    color = lerp(clear, lit, smoothstep(0.44, 0.72, thick) * (0.55 + 0.45 * rain));
    color += float3(1, 0.66, 0.34) * (1 - 0.9 * rain) * (0.30 * pow(toSun, 5) + 0.9 * pow(toSun, 60) + (fine ? 9 * pow(toSun, 1800) : 0));
    return lerp(fogColor * (1 + 0.55 * pow(toSun, 4) * float3(1, 0.82, 0.55)), color, smoothstep(0.0, 0.14, up));
  }
  if (mood < 1.5) return lerp(fogColor, color, smoothstep(0.0, 0.2, up));
  color = lerp(fogColor * 1.25, color * float3(0.50, 0.72, 0.98) + 0.03, smoothstep(0.0, 0.24, up));
  // Two rows of mountains in the mist, the far one paler.
  const float2 round = normalize(float2(c * way.x - s * way.z, s * way.x + c * way.z) + 1e-5);
  for (int i = 0; i < (fine ? 2 : 0); i++) {
    const float top = i ? 0.012 + 0.075 * heap(round * 3.1 + 40, 4) : 0.02 + 0.135 * heap(round * 2.2 + 7, 5);
    const float rock = smoothstep(0.0025, -0.0025, way.y - top) * saturate(0.35 + way.y / top);
    color = lerp(color, fogColor * (i ? 0.62 : 0.86), rock * (i ? 0.85 : 0.8));
  }
  return color;
}

// The fog colour at the horizon, darker overhead.
float3 skyAt(float3 way, bool fine = true) {
  if (day > 0) return greySky(way, fine);
  float3 color = lerp(fogColor, overhead, saturate(way.y * 600 / 260));
#ifdef RAYS
  if (way.y > 0.01) {
    // Clouds that catch the light of the city from below, and stars between them.
    float s, c;
    sincos(compass, s, c);
    const float2 flat = float2(c * way.x - s * way.z, s * way.x + c * way.z);
    const float2 at = flat / (way.y + 0.12) * 1.3 + clouds;
    const float thick = 0.55 * cloudy(at) + 0.28 * cloudy(at * 2.3 + 5) + 0.17 * cloudy(at * 5.1 + 9);
    const float cloud = lerp(smoothstep(0.42, 0.75, thick), 0.75 + 0.5 * thick, rain) * saturate(way.y * 8);     // no gaps in a rain cloud
    const float2 star = flat / (way.y + 1) * 220;
    const float3 r = frac(sin(float3(dot(floor(star), float2(127.1, 311.7)), dot(floor(star), float2(269.5, 183.3)), dot(floor(star), float2(419.2, 371.9)))) * 43758.5453);
    const float shine = step(0.985, r.z) * saturate(1 - 3 * length(frac(star) - 0.3 - 0.4 * r.xy)) * saturate(way.y * 4 - 0.3);
    color = lerp(color + (1 - rain) * shine * float3(0.3, 0.33, 0.4), fogColor * lerp(1.15, 0.5, saturate(way.y * 1.6)), min(1, 0.75 * cloud));
  }
#endif
  return color;
}

// What arrives from one lamp, before we know if something stands in between.
float3 arriving(Lamp l, float3 at, out float3 to) {
  const float3 way = l.at - at;
  const float far = length(way);
  to = way / far;
  if (far > l.range || dot(-to, l.along) < l.wide) return 0;
  const float edge = saturate(1 - pow(far / l.range, 4));
  float strength = edge * edge / max(pow(far, l.decay) + l.close, 0.01);
  if (l.wide > -1) strength *= smoothstep(l.wide, l.narrow, dot(-to, l.along));
  return strength * l.color;
}

#ifdef RAYS
static const uint SEEN = 1, SHINING = 2, CASTS = 4;

// Rays that only ask: is something in between? They go through the back of things, so the side
// that is turned away from the lamp does not get stripes from its own flat triangles.
static float nearest = 0.015;            // m. On flat ground it is smaller, or light creeps in under the tyres
bool blocked(float3 from, float3 way, float far) {
  RayQuery<RAY_FLAG_CULL_BACK_FACING_TRIANGLES | RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH | RAY_FLAG_FORCE_OPAQUE> ray;
  RayDesc r;
  r.Origin = from; r.Direction = way; r.TMin = nearest; r.TMax = far;
  ray.TraceRayInline(world, 0, CASTS, r);
  ray.Proceed();
  return ray.CommittedStatus() == COMMITTED_TRIANGLE_HIT;
}

// Even spots on a round disc. turn: another start for each pixel.
float2 onDisc(int i, int count, float turn) {
  float s, c;
  sincos(i * 2.39996323 + turn * 2 * PI, s, c);
  return sqrt((i + 0.5) / count) * float2(c, s);
}
void sides(float3 n, out float3 a, out float3 b) {
  a = normalize(cross(abs(n.y) < 0.9 ? float3(0, 1, 0) : float3(1, 0, 0), n));
  b = cross(n, a);
}

// How much of a lamp can be seen from here: 0 = in the shadow. Lamps are not points, so shadows
// get softer further from what throws them. Three rays first, and more only at the edge of a shadow.
static const int FIRST = 3;
float open(Lamp l, float3 at, float turn, bool careful) {
  const float3 way = l.at - at;
  const float far = length(way);
  if (!careful) return blocked(at, way / far, far) ? 0 : 1;
  float3 a, b;
  sides(way / far, a, b);
  float free = 0;
  for (int i = 0; i < 16; i++) {
    if (i == FIRST && (free == 0 || free == FIRST)) return free / FIRST;
    const float2 spot = l.size * onDisc((i * 7 + 13) % 16, 16, turn);       // the first ones lie far apart, near the edge
    const float3 to = way + a * spot.x + b * spot.y;
    free += blocked(at, normalize(to), length(to)) ? 0 : 1;
  }
  return free / 16;
}

// How much of the sky can be seen: corners and the road under a car stay dark.
float openSky(float3 at, float3 n, float turn, int count) {
  float3 a, b;
  sides(n, a, b);
  float free = 0;
  for (int i = 0; i < count; i++) {
    const float2 spot = onDisc(i, count, turn);
    free += blocked(at, normalize(a * spot.x + b * spot.y + n * sqrt(1 - dot(spot, spot))), day > 0 ? 9 : 2.5) ? 0 : 1;
  }
  return free / count;
}

// What comes back along a ray: the light of the thing it meets, or the sky.
float3 seenAlong(float3 from, float3 way, uint what, float wide) {
  RayQuery<RAY_FLAG_CULL_BACK_FACING_TRIANGLES | RAY_FLAG_FORCE_OPAQUE> ray;
  RayDesc r;
  r.Origin = from; r.Direction = way; r.TMin = 0.01; r.TMax = 600;
  ray.TraceRayInline(world, 0, what, r);
  ray.Proceed();
  if (ray.CommittedStatus() != COMMITTED_TRIANGLE_HIT) return skyAt(way, what != SEEN);

  const Thing thing = things[ray.CommittedInstanceID() + ray.CommittedGeometryIndex()];
  const uint first = thing.firstCorner + 3 * ray.CommittedPrimitiveIndex();
  Vertex v[3];
  for (uint i = 0; i < 3; i++) {
    if (thing.firstPoint < 0) v[i] = bandPoints[bandCorners[first + i]];
    else v[i] = points[thing.firstPoint + corners[first + i]];
  }
  const float2 part = ray.CommittedTriangleBarycentrics();
  const float3 p = float3(1 - part.x - part.y, part);
  const float3 side = v[0].normal * p.x + v[1].normal * p.y + v[2].normal * p.z;
  const float2 uv = v[0].uv * p.x + v[1].uv * p.y + v[2].uv * p.z;
  const Copy copy = copies[thing.copy];
  const float3 n = normalize(float3(dot(cross(copy.y.xyz, copy.z.xyz), side), dot(cross(copy.z.xyz, copy.x.xyz), side), dot(cross(copy.x.xyz, copy.y.xyz), side)));
  const Look m = looks[thing.look];
  const float far = ray.CommittedRayT();
  float3 base = m.color * copy.color * (m.roughPicture < 0 ? 1 : 0.45);     // the wet road, seen in a mirror
  if (m.surface >= 0) base *= 2 * pictures[NonUniformResourceIndex(m.surface)].SampleLevel(repeated, m.road == 3 ? uv * 0.42 : uv, 2 + log2(max(1, far * wide))).rgb;
  // A far thing needs a smaller picture ("ray cones", 26.6).
  if (m.picture >= 0) base *= pictures[NonUniformResourceIndex(m.picture)].SampleLevel(repeated, uv, log2(max(1, far * wide))).rgb;
  float3 color = base;
  if (!m.plain) {
    const float3 at = from + way * far;
    const float3 diffuse = base * (1 - m.metalness), f0 = lerp(0.04, base, m.metalness);
    color = (m.roughPicture < 0 ? m.glow : 0) + diffuse / PI * min(1, length(side)) * lerp(groundLight, skyLight, 0.5 * n.y + 0.5);
    for (int i = 0; i < lampCount; i++) {
      float3 to;
      float3 light = arriving(lamps[i], at, to);
      if (max(light.r, light.g) < 0.01 || dot(n, to) <= 0) continue;
      light *= shine(n, -way, to, diffuse, f0, max(m.roughness, 0.3));
      if (max(light.r, light.g) > max(0.01, 0.1 * max(color.r, color.g))) light *= open(lamps[i], at + n * 0.004, 0, false);
      color += light;
    }
  }
  const float fog = m.fog * (1 - exp(-pow(fogDensity * far, 2)));
  return lerp(color, fogColor, fog);
}

// Rings where drops of rain fall into standing water: how far they tilt the surface.
float2 rings(float2 at) {
  float2 tilt = 0;
  for (int layer = 0; layer < 2; layer++) {
    const float2 place = at * 5 + layer * 17.3;
    const float2 cell = floor(place);
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
      const float2 c = cell + float2(x, y);
      const float3 r = frac(sin(float3(dot(c, float2(127.1, 311.7)), dot(c, float2(269.5, 183.3)), dot(c, float2(419.2, 371.9)))) * 43758.5453);
      const float age = frac(drops + r.z + layer * 0.5);
      const float2 off = place - c - r.xy;
      const float far = length(off), wave = far - age * 1.1;
      tilt += off / max(far, 1e-3) * sin(wave * 26) * exp(-wave * wave * 60) * (1 - age) * (1 - age);
    }
  }
  return tilt;
}
#endif

// A fixed pattern without lumps, so neighbours never pick the same rays (Jimenez).
float pattern(float2 pixel) { return frac(52.9829189 * frac(dot(floor(pixel), float2(0.06711056, 0.00583715)))); }

// Fields of farmers, further from the road. how: how much of the land here is farmed.
static const float FIELD = 0.42;                                      // times the picture of the grass fits in 1 m
float3 farmed(float3 grass, float2 at, float how) {
  const float far = abs(at.x + 10) - 10;                              // from the nearer edge of the road
  if (how <= 0.02 || far < 24) return grass;
  const float side = at.x > 0 ? 0 : 31;
  const float2 bent = at + 5 * float2(cloudy(at.yx * 0.021), cloudy(at * 0.019)), size = float2(46, 130);
  const float2 cell = floor(bent / size + side), in_ = frac(bent / size + side) * size;
  const float r = frac(sin(dot(cell, float2(127.1, 311.7))) * 43758.5453), other = frac(r * 17.3);
  const float border = min(min(in_.x, size.x - in_.x), min(in_.y, size.y - in_.y));
  float3 crop = float3(0.10, 0.19, 0.035);                             // young corn
  float row = 0.75;
  if (r < 0.24) crop = float3(0.50, 0.42, 0.025);                      // rape in bloom
  else if (r < 0.50) crop = float3(0.34, 0.25, 0.085);                 // wheat
  else if (r < 0.66) { crop = float3(0.115, 0.078, 0.048); row = 0.8; } // ploughed
  else if (r < 0.80) return grass * (0.8 + 0.5 * other);
  const float lie = other > 0.5 ? bent.x : bent.y, width = max(fwidth(lie), 0.001);
  const float deep = r < 0.5 ? 0.14 : 0.5, rows = lerp(1, 1.16 - deep * 1 + deep * saturate(0.5 + sin(lie * 2 * PI / row)), saturate(1 - 1.6 * width / row));
  const float track = smoothstep(0.55, 0.3, abs(abs(frac(lie / 18) * 18 - 9) - 0.9));       // where the tractor drives
  crop *= rows * (0.78 + 0.44 * heap(at * 0.13, 3)) * (1 - 0.35 * track);
  return lerp(grass, crop * (mood > 1.5 ? 0.8 : 1), saturate(how) * smoothstep(0.8, 1.8, border) * smoothstep(24, 27, far));
}

// Tilts the surface where its picture says that it goes up or down. It needs no directions from the model: how the
// place and the height change from this pixel to its neighbours is enough (Mikkelsen, "Bump mapping unparametrized
// surfaces on the GPU").
float3 raised(Look m, float3 n, Point p) {
  Texture2D heights = pictures[NonUniformResourceIndex(m.surface)];
  const float2 at = m.road == 3 ? p.uv * FIELD : p.uv;
  const float here = heights.Sample(repeated, at).a;
  const float2 up = float2(heights.Sample(repeated, at + ddx(at)).a, heights.Sample(repeated, at + ddy(at)).a) - here;
  const float3 x = ddx(p.at), y = ddy(p.at), a = cross(y, n), b = cross(n, x);
  const float all = dot(x, a);
  return normalize(abs(all) * n - sign(all) * m.bump * (up.x * a + up.y * b) + n * 1e-12);
}

[RootSignature(ROOT)]
float4 shapePixel(Point p) : SV_Target {
  const Look m = looks[look];
  float3 base = m.color * p.color;
  if (m.picture >= 0) base *= pictures[NonUniformResourceIndex(m.picture)].Sample(repeated, p.uv).rgb;
  if (m.road == 3) p.uv *= FIELD;
  if (m.surface >= 0) base *= 2 * pictures[NonUniformResourceIndex(m.surface)].Sample(repeated, p.uv).rgb;
  if (m.road == 3) {
    p.uv /= FIELD;                                                  // grass: patches of other plants, and blades close by
    const float patch = heap(p.uv * 0.06, 3), blades = heap(float2(3.7 * p.uv.x + 1.6 * p.uv.y, 2.9 * p.uv.y - 1.9 * p.uv.x), 3), near = saturate(1 - length(eye - p.at) / 45);
    base *= lerp(float3(0.7, 0.9, 0.85), float3(1.5, 1.2, 0.8), patch) * lerp(1, 0.35 + 1.3 * blades, near);
    base = farmed(base, p.uv, p.shade - 1);
    // Too steep for grass: bare rock in layers.
    const float steep = smoothstep(0.86, 0.66, normalize(p.normal).y);
    const float layers = cloudy(p.uv * float2(1.1, 0.16) + 3), cracks = cloudy(p.uv * float2(2.3, 1.9));
    base = lerp(base, float3(0.20, 0.185, 0.165) * (0.45 + 0.75 * layers) * (0.65 + 0.6 * cracks), steep);
  }
  float3 color = base;
  if (!m.plain) {
    const float3 side = normalize(p.normal), v = normalize(eye - p.at);
    float3 n = m.surface >= 0 && m.bump > 0 ? raised(m, side, p) : side;
    const float shade = min(1, p.shade);
    float roughness = m.roughness;
    const float2 road = float2(p.uv.x / 8, p.uv.y / 48);              // the puddles: 16 m wide, 96 m long
    float water = 0;
    if (m.roughPicture >= 0) {
      water = pictures[NonUniformResourceIndex(m.roughPicture)].Sample(repeated, road).r;
    }
    float worn = 0, patchy = 0.5;
    Wet wet = {1, 0, roughness};
    if (m.road == 1) {
      // Tyres polish two dark tracks in every lane, and oil drips between them.
      const float2 lane = float2(frac((p.uv.x * 2 - 8 + 7.2) / 3.6) * 3.6 - 1.8, p.uv.y * 2);
      const float oil = exp(-pow(lane.x / 0.3, 2));
      worn = exp(-pow((abs(lane.x) - 0.78) / 0.24, 2));
      patchy = cloudy(float2(p.uv.x * 1.3, p.uv.y * 0.35)) * 0.6 + cloudy(float2(p.uv.x * 6, p.uv.y * 3)) * 0.4;
      base *= (1.12 - 0.22 * worn * (0.6 + 0.6 * patchy) - 0.16 * oil) * (0.78 + 0.44 * patchy);
      if (m.roughPicture >= 0) {
        const float stone = pictures[NonUniformResourceIndex(m.picture)].Sample(repeated, p.uv).a;
        wet = wetAsphalt(stone, water, worn, patchy, p.uv.x / 4 - 1, length(eye - p.at));
        base *= wet.shade;
        roughness = wet.roughness;
      }
    }
    roughness = clamp(roughness, 0.0525, 1);
    float3 diffuse = base * (1 - m.metalness);
    float3 f0 = lerp(0.04, base, m.metalness);
    const float nv = saturate(dot(n, v));
    if (m.roughPicture >= 0) {
      f0 = WATER;
      diffuse *= 1 - mirrorPart(f0, roughness, nv);                   // light the water sends back never reaches the tar
    }
#ifdef RAYS
    if (m.coat > 0) roughness = max(roughness, 0.5);                  // the paint itself is dull, its lacquer shines
    const float turn = pattern(p.screen.xy);
    const float3 from = p.at + side * (0.002 + 0.0004 * length(eye - p.at));
    if (m.road > 0 || m.flat) nearest = 0.0005;
    if (m.road == 1) {
      if (m.roughPicture < 0) roughness -= 0.13 * worn;
      // The stones: how the height changes from here to the next point tilts the surface.
      const float step = 1.0 / 1024;
      Texture2D stones = pictures[NonUniformResourceIndex(m.picture)];
      const float here = stones.Sample(repeated, p.uv).a;
      const float2 slope = float2(stones.Sample(repeated, p.uv + float2(step, 0)).a, stones.Sample(repeated, p.uv + float2(0, step)).a) - here;
      n = normalize(n + float3(-slope.x, 0, slope.y) * 0.55 * (1 - wet.cover));        // closed water lies flat over them
    }
    if (m.roughPicture >= 0) {
      const float2 tilt = rings(p.uv * 2) * 0.1 * max(water, 0.3 * wet.cover) * saturate(1 - length(eye - p.at) / 25);
      n = normalize(n + float3(tilt.x, 0, tilt.y));
    }
    color = m.roughPicture >= 0 ? 0 : m.glow;
    color += (m.road == 4 || (m.road == 3 && length(eye - p.at) > 25) ? 0.8 : openSky(from, side, turn, day == 0 || length(eye - p.at) < 25 ? 4 : 2)) * shade * diffuse / PI * lerp(groundLight, skyLight, 0.5 * n.y + 0.5);
    for (int i = 0; i < lampCount; i++) {
      float3 to;
      float3 light = arriving(lamps[i], p.at, to);
      if (light.r == 0 || dot(n, to) <= 0) continue;
      light *= shine(n, v, to, diffuse, f0, roughness);
      // Nobody sees the shadow of a lamp that adds almost nothing.
      if (max(light.r, light.g) > max(0.002, 0.06 * max(color.r, color.g))) light *= open(lamps[i], from, turn, m.road != 4);
      color += light;
    }
    // Mirror images. The lamps themselves are already in the light above.
    const float wide = 0.4;
    if (roughness < 0.5 && m.coat == 0) {
      const bool soft = day > 0 && m.road == 1;                       // closer together, or the edge of the woods would make a pattern
      const int count = roughness < 0.1 ? 1 : 4;
      const float a = roughness * roughness * (soft ? 0.45 : 1);
      float3 x, y, sum = 0;
      sides(n, x, y);
      for (int k = 0; k < count; k++) {
        // Rough surfaces send the rays in many directions: pick them the way the surface does.
        float3 h = n;
        if (count > 1) {
          const float u = (k + turn) / count, around = 2 * PI * frac(turn * 7 + k * 0.618034);
          const float c = sqrt((1 - u) / (1 + (a * a - 1) * u));
          h = normalize((x * cos(around) + y * sin(around)) * sqrt(1 - c * c) + n * c);
        }
        float3 way = reflect(-v, h);
        way = normalize(way + side * max(0, 0.02 - dot(way, side)));  // never into the ground
        sum += min(seenAlong(from, way, roughness < 0.1 ? SEEN | SHINING : SEEN, wide), count > 1 ? 1.5 : 8);         // one very bright ray would be a white speck
      }
      color += sum / count * mirrorPart(f0, roughness, nv);
    } else color += shade * lerp(groundLight, skyLight, 0.5 * n.y + 0.5) / PI * mirrorPart(f0, roughness, nv) * 0.3;
    if (m.coat > 0) {
      // Clear lacquer over the paint: a thin, smooth mirror on top.
      const float part = m.coat * (0.04 + 0.96 * pow(1 - nv, 5));
      color = color * (1 - part) + part * min(seenAlong(from, reflect(-v, side), SEEN | SHINING, wide), 14);
    }
#else
    color = m.glow * (m.roughPicture >= 0 ? water : 1);
    color += shade * diffuse / PI * lerp(groundLight, skyLight, 0.5 * n.y + 0.5);
    for (int i = 0; i < lampCount; i++) {
      float3 to;
      const float3 light = arriving(lamps[i], p.at, to);
      color += light * shine(n, v, to, diffuse, f0, roughness);
    }
    const float3 mirrors = mirrorPart(f0, roughness, nv), back = reflect(-v, n);
    // Everything mirrors the sky a little, most of all wet road seen at a flat angle. A rough
    // surface has no sharp line between the sky and the ground.
    const float up = normalize(lerp(back, n, pow(roughness, 4))).y;
    const float wide = 2 * roughness * roughness / (1 + roughness * roughness);
    const float sky = saturate(0.5 * up / max(sqrt(up * up + wide * wide * (1 - up * up)), 1e-4) + 0.5);
    float3 above = lerp(groundLight, skyLight, sky) / PI;
    if (m.roughPicture >= 0 && day > 0) above = lerp(above, skyAt(normalize(float3(back.x, abs(back.y), back.z)), false), saturate(1.3 - 2.2 * roughness));
    color += shade * above * mirrors;
    if (m.mirror > 0) {
      const float3 mirrored = pictures[nightPicture].SampleLevel(smooth, nightPlace(back), roughness * 6).rgb;
      color += m.mirror * (mirrored * mirrors + diffuse * pictures[softNightPicture].SampleLevel(smooth, nightPlace(n), 0).rgb);
    }
#endif
  }
  const float fog = m.fog * fogAt(p.at);
#ifdef ADDED
  return float4(color * m.opacity * (1 - fog), 0);                    // light that is added to what is there
#else
  float opacity = m.opacity;
  if (opacity < 1 && m.plain && m.picture >= 0) {                     // a soft shadow: only its shape comes from the picture
    opacity *= base.r;
    color = 0;
  }
  return float4(lerp(color, fogColor, fog), opacity < 1 ? opacity : p.drift);
#endif
}

struct Screen { float4 screen : SV_Position; float2 uv : UV; };

// One triangle that covers the whole screen.
[RootSignature(ROOT)]
Screen fullVertex(uint number : SV_VertexID) {
  Screen s;
  s.uv = float2((number << 1) & 2, number & 2);
  s.screen = float4(s.uv * float2(2, -2) + float2(-1, 1), 1, 1);
  return s;
}

float3 seen(float2 uv, float depth) {                                 // the point on the screen, seen from the camera
  const float4 p = mul(fromScreen, float4(uv * float2(2, -2) + float2(-1, 1), depth, 1));
  return p.xyz / p.w;
}

[RootSignature(ROOT)]
float4 skyPixel(Screen s) : SV_Target {
  const float3 way = normalize(mul(seen(s.uv, 1), (float3x3)toView));
  return float4(skyAt(way), 1);
}

float random(float2 at) { return frac(sin(fmod(dot(at, float2(12.9898, 78.233)), PI)) * 43758.5453); }

// Real motion blur. For every pixel we work out where that piece of road was a moment ago, and
// smear the picture between the two places. Near things smear a lot, far things barely move.
[RootSignature(ROOT)]
float4 blurPixel(Screen s) : SV_Target {
  float depth = depths.Load(int2(s.screen.xy), 0);
  const float4 here = pictures[look].SampleLevel(exact, s.uv, 0);
  if (depth >= 1 && day > 0) {                                         // but a tree that flies past smears over it
    const float2 away = normalize(s.uv - 0.5 + 1e-4) * screen.y * 0.011, beside = float2(-away.y, away.x);
    for (int k = 1; k <= 4; k++) {
      depth = min(depth, depths.Load(int2(clamp(s.screen.xy - away * k, 0, screen - 1)), 0));
      depth = min(depth, depths.Load(int2(clamp(s.screen.xy + away * k, 0, screen - 1)), 0));
      depth = min(depth, depths.Load(int2(clamp(s.screen.xy + beside * (k - 2.5), 0, screen - 1)), 0));
    }
  }
  if (depth >= 1) return float4(here.rgb, 1);                          // the sky does not smear
  const float4 before = mul(toScreen, float4(seen(s.uv, depth) + movement, 1));
  float2 smear = before.xy / before.w * float2(0.5, -0.5) + 0.5 - s.uv;
  smear *= min(1, here.a);                                             // cars that move along with us stay sharp
  smear *= min(1, 0.12 / max(length(smear), 1e-5));
  const float jitter = random(s.screen.xy);                            // hides the separate samples
  float3 total = 0;
  for (int i = 0; i < 14; i++) total += pictures[look].SampleLevel(smooth, s.uv + smear * (i + jitter) / 14, 0).rgb;
  return float4(total / 14, 1);
}

// Glare. Very bright things spill light over what is around them, like in an eye or a camera. The
// bright parts are blurred at smaller and smaller sizes and added up again.
float3 bright(float2 uv) {
  const float3 c = pictures[look].SampleLevel(smooth, uv, 0).rgb;
  if (onlyBright == 0) return c;
  const float3 calm = min(c, 12);
  const float most = max(calm.r, max(calm.g, calm.b));
  return calm * max(most - 0.9, 0) / max(most, 1e-4) / (1 + 0.15 * most);
}
[RootSignature(ROOT)]
float4 shrinkPixel(Screen s) : SV_Target {
  const float2 p = pixelSize;
  return float4(0.5 * bright(s.uv) + 0.125 * (bright(s.uv - p) + bright(s.uv + p) + bright(s.uv + p * float2(-1, 1)) + bright(s.uv + p * float2(1, -1))), 1);
}
[RootSignature(ROOT)]
float4 growPixel(Screen s) : SV_Target {
  float3 sum = 0;
  for (int y = -1; y <= 1; y++) {
    for (int x = -1; x <= 1; x++) sum += (2 - abs(x)) * (2 - abs(y)) * pictures[look].SampleLevel(smooth, s.uv + float2(x, y) * pixelSize, 0).rgb;
  }
  return float4(0.9 * sum / 16, 1);
}

// The wide range of brightness, squeezed into what a screen can show, like film does.
float3 film(float3 color) {
  color = mul(float3x3(0.59719, 0.35458, 0.04823, 0.076, 0.90834, 0.01566, 0.0284, 0.13383, 0.83777), color / 0.6);
  color = (color * (color + 0.0245786) - 0.000090537) / (color * (0.983729 * color + 0.432951) + 0.238081);
  return saturate(mul(float3x3(1.60475, -0.53108, -0.07367, -0.10208, 1.10813, -0.00605, -0.00327, -0.07276, 1.07602), color));
}
// A small wide camera on the helmet. Straight lines bend a little, things right in front of it are not sharp, and
// in the rain there are drops on its glass. All sizes are parts of the height of the picture.
static const float MOST_BLUR = 0.011;
float tooClose(float2 uv) {                                            // how wide a point is smeared: only the bike is that close
  const float depth = depths.Load(int2(clamp(uv, 0, 0.9999) * screen), 0);
  return depth >= 1 ? 0 : MOST_BLUR * saturate((0.55 + seen(uv, depth).z) / 0.26);
}
// Bends the picture like a wide lens. The corners stay where they are.
float2 bent(float2 uv) {
  const float wide = screen.x / screen.y, half = 1 / toScreen._22, corner = length(float2(wide, 1));
  const float2 p = (uv * 2 - 1) * float2(wide, 1);
  const float far = max(length(p), 1e-4), most = atan(corner * half);
  const float from = tan(far / corner * most) / half;
  return uv + 0.5 * lens * (p * (from / far - 1)) / float2(wide, 1) * 0.5;
}
// Drops land, stay for a few seconds while the wind pulls at them, and dry. xy: how they bend the light, z: how thick.
float3 dropsAt(float2 uv) {
  float3 all = 0;
  for (int layer = 0; layer < 2; layer++) {
    const float cells = layer ? 7 : 3.2;
    const float2 at = float2(uv.x * screen.x / screen.y, uv.y) * cells + layer * 5.3, cell = floor(at);
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
      const float2 c = cell + float2(x, y);
      const float slot = seconds / (layer ? 2.3 : 4.1) + frac(sin(dot(c, float2(41.3, 289.1))) * 43758.5);
      const float3 r = frac(sin(float3(dot(c, float2(127.1, 311.7)), dot(c, float2(269.5, 183.3)), dot(c, float2(419.2, 371.9))) + floor(slot) * 7.13) * 43758.5453);
      if (r.z > (layer ? 0.16 : 0.24)) continue;
      const float age = frac(slot);
      const float2 off = at - c - 0.15 - 0.7 * r.xy - (uv - 0.5) * 0.5 * age * age;
      const float turn = atan2(off.y, off.x), size = (0.07 + 0.75 * r.z) * (1 + 0.10 * sin(2 * turn + r.x * 9) + 0.05 * sin(3 * turn + r.y * 9));
      const float thick = smoothstep(1, 0.2, length(off) / size) * smoothstep(0, 0.03, age) * smoothstep(1, 0.6, age);
      if (thick > all.z) all = float3(-off / cells * thick, thick);
    }
  }
  return all;
}
float3 throughLens(float2 uv) {
  const float2 square = float2(screen.y / screen.x, 1);
  uv = bent(uv);
  float wet = 0;
  if (rain > 0) {
    const float3 drop = dropsAt(uv);
    uv += drop.xy * 0.9 * square;
    wet = 0.022 * drop.z;
  }
  const float mine = max(tooClose(uv), wet);
  float around = mine;
  for (int k = 0; k < 6 && around == 0; k++) around = tooClose(uv + MOST_BLUR * float2(cos(k * 1.047), sin(k * 1.047)) * square);
  const float3 sharp = pictures[look].SampleLevel(smooth, uv, 0).rgb;
  if (around == 0) return sharp;
  const float reach = max(MOST_BLUR, wet);
  float4 sum = float4(sharp, 1);
  for (int i = 0; i < 28; i++) {
    const float far = reach * sqrt((i + 0.5) / 28), a = i * 2.39996323;
    const float2 spot = uv + far * float2(cos(a), sin(a)) * square;
    // A point counts here if it is smeared as far as this, or if this pixel is.
    if (far > mine && far > tooClose(spot)) {
      sum += float4(sharp, 1);
      continue;
    }
    sum += float4(min(pictures[look].SampleLevel(smooth, spot, 0).rgb, 6), 1);
  }
  return sum.rgb / sum.a;
}
[RootSignature(ROOT)]
float4 finishPixel(Screen s) : SV_Target {
  float3 color = lens > 0 ? throughLens(s.uv) : pictures[look].SampleLevel(exact, s.uv, 0).rgb;
  color += glareStrength * pictures[firstCopy].SampleLevel(smooth, lens > 0 ? bent(s.uv) : s.uv, 0).rgb;
  const float2 off = s.uv - 0.5;
  color = film(color * (1 - (0.45 + 0.4 * lens) * dot(off, off)));                    // a lens is a little darker in the corners
  if (day > 0) {                                                       // a cold, dull day
    const float grey = dot(color, float3(0.2126, 0.7152, 0.0722));
    color = mood == 0 && rain == 0 ? lerp(grey, color, 1.06) * float3(1.01, 1, 0.985) : lerp(grey, color, mood == 1 ? 0.5 : 0.86) * float3(0.955, 0.995, 1.05);
    if (mood == 0 && rain == 0) color = 1.04 * pow(max(color, 0), 1.12);
    if (mood == 1) color = 0.62 * pow(max(color, 0), 1.22) * float3(0.96, 1.0, 1.07);   // like a film that was exposed too short
    if (mood == 3) color = 1.05 * pow(max(lerp(dot(color, float3(0.2126, 0.7152, 0.0722)), color, 1.16), 0), 1.04) * float3(1.09, 1.02, 0.92);   // warm
    if (mood == 2) color = pow(max(color, 0), 1.08) * float3(0.86, 0.98, 1.10);
  }
  color = lerp(12.92 * color, 1.055 * pow(max(color, 1e-6), 1 / 2.4) - 0.055, step(0.0031308, color));
  return float4(color + (random(s.screen.xy) - 0.5) / 255, 1);         // hides stripes in the dark sky
}

// Flat things over the picture: rounded boxes and letters.
struct Flat { float4 screen : SV_Position; float2 uv : UV; float2 size : SIZE; float round : ROUND; float4 color : COLOR; };
[RootSignature(ROOT)]
Flat flatVertex(float2 at : AT, float2 uv : UV, float2 size : SIZE, float round : ROUND, float4 color : COLOR) {
  Flat f;
  f.screen = float4(at / screen * float2(2, -2) + float2(-1, 1), 0, 1);
  f.uv = uv; f.size = size; f.round = round; f.color = color;
  return f;
}
[RootSignature(ROOT)]
float4 flatPixel(Flat f) : SV_Target {
  if (f.size.x <= 0) return f.color * float4(1, 1, 1, pictures[look].Sample(exact, f.uv).r);
  const float2 q = abs(f.uv) - f.size + f.round;
  const float outside = length(max(q, 0)) + min(max(q.x, q.y), 0) - f.round;
  return f.color * float4(1, 1, 1, saturate(0.5 - outside));
}
