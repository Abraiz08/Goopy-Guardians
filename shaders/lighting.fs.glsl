#version 330 core

uniform sampler2D albedoTex; 
uniform sampler2D normalTex;
uniform sampler2D heightTex;
uniform sampler2D bakeStrengthTex;

uniform vec2 G_BUFFER_MAX_DIMENSIONS;

uniform vec2 cameraPosition;
uniform vec2 cameraDimensions;


// G-buffer inputs
in vec2 v_positionWorld;
in vec2 v_uv;

in vec2 v_pos;

out vec4 fragColor;


struct PointLight {
    vec4 positionRadius;
    vec4 colorFallOff;
};

struct InfiniteLight {
    vec4 directionRayLength;
    vec4 color;
};

#define MAX_SIMPLE_LIGHTS 100
layout(std140) uniform simpleLightsBlock {
    PointLight simpleLights[MAX_SIMPLE_LIGHTS];
};
uniform int numSimpleLightsInUse;


#define MAX_SHADOW_LIGHTS 100
layout(std140) uniform shadowLightsBlock {
    PointLight shadowLights[MAX_SHADOW_LIGHTS];
};
uniform int numShadowLightsInUse;


#define MAX_INFINITE_LIGHTS 1
layout(std140) uniform infiniteLightsBlock {
    InfiniteLight infiniteLights[MAX_INFINITE_LIGHTS];
};
uniform int numInfiniteLightsInUse;


uniform vec3 ambientLight;

vec3 lightWithDistance(PointLight light, float distance) {
    return light.colorFallOff.rgb * ((light.positionRadius.a - distance) / ((light.colorFallOff.a * distance * distance) + light.positionRadius.a));
}

vec3 decodeNormal(vec2 uv) {

    return normalize(texture(normalTex, uv).rgb * 2.0 - 1.0);
}

vec2 toUV(vec2 worldPos) { 

    vec2 cameraBottomLeftWorldPos;
    cameraBottomLeftWorldPos.x = cameraPosition.x - 0.5 * cameraDimensions.x;
    cameraBottomLeftWorldPos.y = cameraPosition.y + 0.5 * cameraDimensions.y;

    vec2 uv = (worldPos - cameraBottomLeftWorldPos) / G_BUFFER_MAX_DIMENSIONS;
    uv.y = -uv.y;
    return uv;
}


float getZ(vec2 uv) {

    vec4 fragZInfo = texture(heightTex, uv);

    return fragZInfo.r * 16.0;


//    if (fragZInfo.b <= 0.0) {
//        return -10000.0;
//    } else {
//        return fragZInfo.r * 16.0;
//    }

}

bool simpleOcclusionCheck(float rayHeight, vec2 cell_pos) {
    
    float terrainHeight = getZ(toUV(cell_pos));

    return (rayHeight < terrainHeight);
}

vec3 phongDiffuse(vec3 albedo, vec3 lightColor, vec3 lightDir, vec3 normal) {

    return albedo * lightColor * max(dot(lightDir, normal), 0.0);
}

vec3 phongColor(vec3 lightDir, vec3 lightColor) {

    vec3 albedo = texture(albedoTex, v_uv).rgb;
    vec3 normal = decodeNormal(v_uv);

    vec3 diffuseComponent = phongDiffuse(albedo, lightColor, lightDir, normal);

    return diffuseComponent;
}

bool DDAOcclusionCheck(vec3 startPoint, vec3 endPoint) {

    float LARGE_NUMBER = 10000.0;

    vec3 displacement = endPoint - startPoint;
    vec2 step = sign(displacement.xy);
    vec2 tStep;
    vec2 tCurrBound;
    vec2 currCell = startPoint.xy;
    vec2 firstBound = currCell + step;

    if (displacement.x  == 0.0) {
        tStep.x = 1.0;
        tCurrBound.x = LARGE_NUMBER;
    } else {
        tStep.x = abs(1.0 / displacement.x);
        tCurrBound.x = abs((firstBound.x - startPoint.x) / displacement.x);
    }

    if (displacement.y == 0.0) {
        tStep.y = 1.0;
        tCurrBound.y = LARGE_NUMBER;
    } else {
        tStep.y = abs(1.0 / displacement.y);
        tCurrBound.y = abs((firstBound.y - startPoint.y) / displacement.y);
    }


    bool occluded = false;
    float t = 0.0;
    vec2 currStep;

    while (t < 1.0) {

        // Step DDA
        if (tCurrBound.x < tCurrBound.y) {
            t = tCurrBound.x;
            tCurrBound.x += tStep.x;
            currStep = vec2(step.x, 0.0);

        } else {
            t = tCurrBound.y;
            tCurrBound.y += tStep.y;
            currStep = vec2(0.0, step.y);
        }

        vec3 rayCurrPos = mix(startPoint, endPoint, t);

        // Check exiting current cell
        if (simpleOcclusionCheck(rayCurrPos.z, currCell)) {
            occluded = true;
            break;
        }

        currCell += currStep;

        // Check entering next cell
        if (simpleOcclusionCheck(rayCurrPos.z, currCell)) {
            occluded = true;
            break;
        }
    }

    return occluded;
}

vec3 simpleLighting() {

    vec3 totalLight = vec3(0.0);

    for (int i = 0; i < numSimpleLightsInUse; i++) {
        PointLight light = simpleLights[i];

        vec3 fragPos = vec3(v_positionWorld, getZ(v_uv));
        vec3 lightPos = light.positionRadius.xyz;
        vec3 displacement = lightPos - fragPos;

        if (length(displacement) > light.positionRadius.a) continue;

        vec3 normal = decodeNormal(v_uv);
        float normalFactor = max(dot(normal, normalize(displacement)), 0.0);
        if (normalFactor == 0.0) continue;

        vec3 lightColor = lightWithDistance(light, length(displacement));
        vec3 color = phongColor(normalize(displacement), lightColor);

        totalLight += color;
    }

    return totalLight;
}


vec3 shadowLighting() {

    vec3 totalLight = vec3(0.0);

    for (int i = 0; i < numShadowLightsInUse; i++) {
        PointLight light = shadowLights[i];


        vec3 fragPos = vec3(v_positionWorld, getZ(v_uv));
        vec3 lightPos = light.positionRadius.xyz;
        vec3 displacement = lightPos - fragPos;

        if (length(displacement) > light.positionRadius.a) continue;

        vec3 normal = decodeNormal(v_uv);
        float normalFactor = max(dot(normal, normalize(displacement)), 0.0);
        if (normalFactor == 0.0) continue;

        if (DDAOcclusionCheck(fragPos, lightPos)) continue;

        vec3 lightColor = lightWithDistance(light, length(displacement));
        vec3 color = phongColor(normalize(displacement), lightColor);

        totalLight += color;
        
    }

    return totalLight;
}


vec3 infiniteLighting() {

    vec3 totalLight = vec3(0);

    for (int i = 0; i < 1; i++) {
        
        InfiniteLight light = infiniteLights[i];

        vec3 fragPos = vec3(v_positionWorld, getZ(v_uv));
        vec3 lightDir = normalize(light.directionRayLength.xyz);
        
        vec3 normal = decodeNormal(v_uv);
        float normalFactor = max((dot(normal, lightDir)), 0.0);

        if (normalFactor == 0.0) continue;

        vec3 lightPos = fragPos + (lightDir * light.directionRayLength.a);

        // DDA Setup
        if (DDAOcclusionCheck(fragPos, lightPos)) continue;

        vec3 color = phongColor(lightDir, light.color.rgb);

        totalLight += color;
    }

    return totalLight;
}

vec3 ambientLighting() {
    return texture(albedoTex, v_uv).rgb * ambientLight;
} 


void main() {


    vec3 dynamicLight = simpleLighting() + shadowLighting() + infiniteLighting() + ambientLighting();

    vec3 bakedLight = texture(albedoTex, v_uv).rgb;

    float bakeStrength = texture(bakeStrengthTex, v_uv).r;

    vec3 mixedLight = mix(dynamicLight, bakedLight, bakeStrength);

    fragColor = vec4(mixedLight, 1.0);
}