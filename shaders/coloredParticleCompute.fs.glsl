#version 330 core

#define PI 3.1415926538

layout (location = 0) out vec4 rt1; // pos, lifetime, maxLifetime
layout (location = 1) out vec4 rt2; // scale, color

in vec2 pos;
in float lifetime;
in float maxLifetime;
in float scale;
in float idx;

uniform vec2 source;
uniform vec2 emitDir;
uniform float randomDirStrength;
uniform int shape;
uniform vec2 wh;
uniform vec4 startColor;
uniform vec4 endColor;
uniform vec2 lifetimeMinMax;
uniform vec2 scaleMinMax;
uniform bool stopEmitting;
uniform float deltaTime;

// from: https://thebookofshaders.com/10/
float random(vec2 st) {
      return fract(sin(dot(st.xy + vec2(5.f, 0.),vec2(12.9898f,78.233f)))*43758.5453123f);
}

void main() {
  // gen random numbers
  // note rand1 and rand2 are complements as well as rand3 and rand4
  float seed = idx + deltaTime;
  float rand1 = random(vec2(seed, seed));
  float rand2 = random(vec2(-seed, -seed));
  float rand3 = random(vec2(seed, -seed));
  float rand4 = random(vec2(-seed, seed));
  
  // check if we've expired this particle
  if (lifetime >= maxLifetime)
  {
    // check if we should stop emitting new particles
    if (stopEmitting)
    {
      rt1 = vec4(0.f, 0.f, 0.f, 0.f);
      rt2 = vec4(0.f, 0.f, 0.f, 0.f);
      return;
    }

    // create a new particle
    vec2 newPos;

    // find new spawn point
    if (shape == 0)
    {
      // circle
      float angle = 2*PI*rand1;
      newPos = vec2(cos(angle), sin(angle));
      newPos = newPos * wh.x * rand2;
      newPos += source;
    }
    else if (shape == 1)
    {
      // rect
      newPos = vec2(wh.x * (rand1-0.5f), wh.y * (rand2-0.5f));
      newPos += source;
    }
    rt1.xy = newPos;

    // reset lifetime
    rt1.z = 0.f;
    rt1.w = lifetimeMinMax.x + (rand3 * (lifetimeMinMax.y - lifetimeMinMax.x));
    rt2.x = scaleMinMax.x + (rand4 * (scaleMinMax.y - scaleMinMax.x));
    rt2.yzw = startColor.rgb;
    return;
  }
  
  // update particle values
  // find a (slightly randomized) direction vector
  vec2 updated = emitDir + (randomDirStrength * normalize(vec2(rand1-0.5f, rand2-0.5f)));
  rt1.xy = pos + (updated * deltaTime);
  rt1.z = lifetime + deltaTime;
  rt1.w = maxLifetime;

  rt2.x = scale;
  rt2.yzw = mix(startColor, endColor, lifetime / maxLifetime).rgb;
}
