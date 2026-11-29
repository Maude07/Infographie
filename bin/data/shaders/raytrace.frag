#version 150

const int MAX_OBJECTS = 16;
const int MAX_LIGHTS = 8;
const int SHAPE_SPHERE = 0;
const int SHAPE_BOX = 1;
const int SHAPE_CYLINDER = 2;
const int SHAPE_CONE = 3;
const int LIGHT_AMBIENT = 0;
const int LIGHT_DIRECTIONAL = 1;
const int LIGHT_POINT = 2;
const int LIGHT_SPOT = 3;

const int NO_OBJECT = -1;
const int FLOOR = MAX_OBJECTS;
const float NO_HIT = 1e20;
const float SURFACE_OFFSET = 0.5;
const float RAY_EPSILON = 1e-3;

uniform mat4 inverseViewProjection;
uniform vec2 viewportSize;

uniform int objectCount;
uniform int objectType[MAX_OBJECTS];
uniform mat4 objectWorldToLocal[MAX_OBJECTS];
uniform vec3 objectColor[MAX_OBJECTS];

uniform int floorEnabled;
uniform float floorY;
uniform int shadowsEnabled;

const int MAX_BOUNCES = 5;
const float MIN_WEIGHT = 0.01;
uniform int reflectionsEnabled;
uniform int refractionsEnabled;
uniform int maxBounces;
uniform float objectReflectivity;
uniform float floorReflectivity;
uniform float objectIOR[MAX_OBJECTS];

uniform int lightCount;
uniform int lightType[MAX_LIGHTS];
uniform vec3 lightPosition[MAX_LIGHTS];
uniform vec3 lightDirection[MAX_LIGHTS];
uniform vec3 lightColor[MAX_LIGHTS];
uniform vec3 lightAttenuation[MAX_LIGHTS];
uniform float lightSpotCosCutoff[MAX_LIGHTS];
uniform float lightSpotExponent[MAX_LIGHTS];

out vec4 outputColor;

struct Hit {
    float t;
    vec3 normal;
    int id;
};

float intersectSphere(vec3 ro, vec3 rd, out vec3 normal) {
    float a = dot(rd, rd);
    float b = dot(ro, rd);
    float c = dot(ro, ro) - 0.25;
    float discriminant = b * b - a * c;
    if (discriminant < 0.0) return NO_HIT;

    float root = sqrt(discriminant);
    float t = (-b - root) / a;
    if (t < 0.0) t = (-b + root) / a;
    if (t < 0.0) return NO_HIT;

    normal = normalize(ro + rd * t);
    return t;
}

float intersectBox(vec3 ro, vec3 rd, out vec3 normal) {
    vec3 inverseDirection = 1.0 / rd;
    vec3 t0 = (-0.5 - ro) * inverseDirection;
    vec3 t1 = ( 0.5 - ro) * inverseDirection;
    vec3 tNear = min(t0, t1);
    vec3 tFar = max(t0, t1);
    float tEnter = max(max(tNear.x, tNear.y), tNear.z);
    float tExit = min(min(tFar.x, tFar.y), tFar.z);
    if (tEnter > tExit || tExit < 0.0) return NO_HIT;

    float t = tEnter > 0.0 ? tEnter : tExit;
    vec3 hitPoint = ro + rd * t;
    vec3 p = abs(hitPoint);
    vec3 s = sign(hitPoint);
    if (p.x > p.y && p.x > p.z) normal = vec3(s.x, 0.0, 0.0);
    else if (p.y > p.z) normal = vec3(0.0, s.y, 0.0);
    else normal = vec3(0.0, 0.0, s.z);
    return t;
}

float intersectSide(vec3 ro, vec3 rd, float a, float b, float c) {
    if (abs(a) < 1e-8) {
        if (abs(b) < 1e-8) return NO_HIT;
        float t = -c / (2.0 * b);
        return (t > 0.0 && abs(ro.y + rd.y * t) <= 0.5) ? t : NO_HIT;
    }
    float discriminant = b * b - a * c;
    if (discriminant < 0.0) return NO_HIT;

    float root = sqrt(discriminant);
    float t0 = (-b - root) / a;
    float t1 = (-b + root) / a;
    if (t0 > t1) { float tmp = t0; t0 = t1; t1 = tmp; }
    if (t0 > 0.0 && abs(ro.y + rd.y * t0) <= 0.5) return t0;
    if (t1 > 0.0 && abs(ro.y + rd.y * t1) <= 0.5) return t1;
    return NO_HIT;
}

float intersectCap(vec3 ro, vec3 rd, float capY, float radius) {
    if (abs(rd.y) < 1e-8) return NO_HIT;
    float t = (capY - ro.y) / rd.y;
    if (t <= 0.0) return NO_HIT;
    vec2 p = ro.xz + rd.xz * t;
    return dot(p, p) <= radius * radius ? t : NO_HIT;
}

float intersectCylinder(vec3 ro, vec3 rd, out vec3 normal) {
    normal = vec3(0.0);
    float a = dot(rd.xz, rd.xz);
    float b = dot(ro.xz, rd.xz);
    float c = dot(ro.xz, ro.xz) - 0.25;

    float t = intersectSide(ro, rd, a, b, c);
    if (t < NO_HIT) {
        vec3 p = ro + rd * t;
        normal = vec3(p.x, 0.0, p.z);
    }
    float tTop = intersectCap(ro, rd, 0.5, 0.5);
    if (tTop < t) { t = tTop; normal = vec3(0.0, 1.0, 0.0); }
    float tBottom = intersectCap(ro, rd, -0.5, 0.5);
    if (tBottom < t) { t = tBottom; normal = vec3(0.0, -1.0, 0.0); }
    return t;
}

float intersectCone(vec3 ro, vec3 rd, out vec3 normal) {
    const float k2 = 0.25;
    normal = vec3(0.0);
    float w = 0.5 - ro.y;
    float a = dot(rd.xz, rd.xz) - k2 * rd.y * rd.y;
    float b = dot(ro.xz, rd.xz) + k2 * w * rd.y;
    float c = dot(ro.xz, ro.xz) - k2 * w * w;

    float t = intersectSide(ro, rd, a, b, c);
    if (t < NO_HIT) {
        vec3 p = ro + rd * t;
        normal = vec3(p.x, k2 * (0.5 - p.y), p.z);
    }
    float tBase = intersectCap(ro, rd, -0.5, 0.5);
    if (tBase < t) { t = tBase; normal = vec3(0.0, -1.0, 0.0); }
    return t;
}

float intersectObjectLocal(int type, vec3 ro, vec3 rd, out vec3 localNormal) {
    if (type == SHAPE_SPHERE)        return intersectSphere(ro, rd, localNormal);
    if (type == SHAPE_BOX)           return intersectBox(ro, rd, localNormal);
    if (type == SHAPE_CYLINDER)      return intersectCylinder(ro, rd, localNormal);
    return intersectCone(ro, rd, localNormal);
}

Hit intersectObjectWorld(int objectId, vec3 ro, vec3 rd, float maxT, float minT) {
    Hit hit;
    hit.t = maxT;
    hit.id = NO_OBJECT;
    hit.normal = vec3(0.0);

    vec3 localOrigin = (objectWorldToLocal[objectId] * vec4(ro, 1.0)).xyz;
    vec3 localDirection = mat3(objectWorldToLocal[objectId]) * rd;
    vec3 localNormal;
    float t = intersectObjectLocal(objectType[objectId], localOrigin, localDirection, localNormal);
    if (t > minT && t < maxT) {
        hit.t = t;
        hit.id = objectId;
        hit.normal = normalize(transpose(mat3(objectWorldToLocal[objectId])) * localNormal);
    }
    return hit;
}

Hit traceScene(vec3 ro, vec3 rd, float maxT, float minT) {
    Hit hit;
    hit.t = maxT;
    hit.id = NO_OBJECT;
    hit.normal = vec3(0.0);

    for (int i = 0; i < MAX_OBJECTS; ++i) {
        if (i >= objectCount) break;

        vec3 localOrigin = (objectWorldToLocal[i] * vec4(ro, 1.0)).xyz;
        vec3 localDirection = mat3(objectWorldToLocal[i]) * rd;

        vec3 localNormal;
        float t = intersectObjectLocal(objectType[i], localOrigin, localDirection, localNormal);

        if (t > minT && t < hit.t) {
            hit.t = t;
            hit.id = i;
            hit.normal = normalize(transpose(mat3(objectWorldToLocal[i])) * localNormal);
        }
    }

    if (floorEnabled == 1 && abs(rd.y) > 1e-6) {
        float t = (floorY - ro.y) / rd.y;
        if (t > minT && t < hit.t) {
            hit.t = t;
            hit.id = FLOOR;
            hit.normal = vec3(0.0, -1.0, 0.0);
        }
    }
    return hit;
}

float surfaceBias(int objectId) {
    float inverseScale = length(mat3(objectWorldToLocal[objectId])[0]);
    float extent = inverseScale > 1e-6 ? 1.0 / inverseScale : 1.0;
    return max(RAY_EPSILON, extent * 0.04);
}

vec3 transmissionTint(float ior) {
    if (ior > 1.0 && ior < 1.4) {
        return vec3(0.55, 0.82, 1.0);
    }
    return vec3(1.0);
}

float surfaceIOR(int objectId) {
    if (objectId == FLOOR || objectId == NO_OBJECT) {
        return 0.0;
    }
    return objectIOR[objectId];
}

vec3 floorColor(vec3 p) {
    float checker = mod(floor(p.x / 50.0) + floor(p.z / 50.0), 2.0);
    return mix(vec3(0.55), vec3(0.75), checker);
}

vec3 shade(vec3 p, vec3 n, vec3 viewDirection, vec3 albedo) {
    vec3 color = vec3(0.0);
    vec3 shadowOrigin = p + n * SURFACE_OFFSET;

    for (int i = 0; i < MAX_LIGHTS; ++i) {
        if (i >= lightCount) break;

        if (lightType[i] == LIGHT_AMBIENT) {
            color += albedo * lightColor[i];
            continue;
        }

        vec3 l;
        float distanceToLight;
        float attenuation = 1.0;
        if (lightType[i] == LIGHT_DIRECTIONAL) {
            l = -lightDirection[i];
            distanceToLight = NO_HIT;
        } else {
            vec3 toLight = lightPosition[i] - p;
            distanceToLight = length(toLight);
            l = toLight / max(distanceToLight, 0.0001);
            vec3 k = lightAttenuation[i];
            attenuation = 1.0 / max(k.x + k.y * distanceToLight + k.z * distanceToLight * distanceToLight, 0.0001);

            if (lightType[i] == LIGHT_SPOT) {
                float cosAngle = dot(-l, lightDirection[i]);
                attenuation *= cosAngle >= lightSpotCosCutoff[i]
                    ? pow(max(cosAngle, 0.0), lightSpotExponent[i])
                    : 0.0;
            }
        }

        float diffuse = max(dot(n, l), 0.0);
        if (diffuse <= 0.0 || attenuation <= 0.0) continue;

        if (shadowsEnabled == 1) {
            Hit shadowHit = traceScene(shadowOrigin, l, distanceToLight, 0.0);
            if (shadowHit.id != NO_OBJECT && surfaceIOR(shadowHit.id) <= 0.0) continue;
        }

        vec3 halfway = normalize(l + viewDirection);
        float specular = 0.3 * pow(max(dot(n, halfway), 0.0), 32.0);
        color += (albedo * diffuse + specular) * lightColor[i] * attenuation;
    }
    return min(color, vec3(1.0));
}

vec3 backgroundColor(vec3 rd) {
    float up = clamp(-rd.y * 0.5 + 0.5, 0.0, 1.0);
    return mix(vec3(0.35, 0.35, 0.40), vec3(0.65, 0.75, 0.90), up);
}

float schlickFresnel(vec3 incident, vec3 normal, float ior) {
    float cosTheta = clamp(dot(-incident, normal), 0.0, 1.0);
    float r0 = (ior - 1.0) / (ior + 1.0);
    r0 *= r0;
    return r0 + (1.0 - r0) * pow(1.0 - cosTheta, 5.0);
}

vec3 interfaceNormal(vec3 rd, vec3 outwardNormal) {
    return dot(rd, outwardNormal) < 0.0 ? outwardNormal : -outwardNormal;
}

vec3 refractRay(vec3 incident, vec3 outwardNormal, float n1, float n2) {
    float eta = n1 / n2;
    vec3 normal = interfaceNormal(incident, outwardNormal);
    vec3 refracted = refract(incident, normal, eta);
    return dot(refracted, refracted) < 1e-8 ? vec3(0.0) : refracted;
}

vec3 specularOnly(vec3 p, vec3 n, vec3 viewDirection) {
    return shade(p, n, viewDirection, vec3(0.0));
}

void main() {
    vec2 ndc = gl_FragCoord.xy / viewportSize * 2.0 - 1.0;
    vec4 nearPoint = inverseViewProjection * vec4(ndc, -1.0, 1.0);
    vec4 farPoint = inverseViewProjection * vec4(ndc, 1.0, 1.0);
    vec3 ro = nearPoint.xyz / nearPoint.w;
    vec3 rd = normalize(farPoint.xyz /farPoint.w - ro);

    vec3 color = vec3(0.0);
    vec3 throughput = vec3(1.0);
    float weight = 1.0;
    bool secondaryRays =
        reflectionsEnabled == 1 || refractionsEnabled == 1;
    int bounces = secondaryRays ? maxBounces : 0;

    for (int bounce = 0; bounce <= MAX_BOUNCES; ++bounce) {
        Hit hit = traceScene(ro, rd, NO_HIT, 0.0);
        if (hit.id == NO_OBJECT) {
            if (bounce == 0) discard;
            color += weight * throughput * backgroundColor(rd);
            break;
        }

        vec3 p = ro + rd * hit.t;
        vec3 n = dot(hit.normal, rd) > 0.0 ? -hit.normal : hit.normal;

        vec3 albedo;
        float reflectivity;
        float materialIor = surfaceIOR(hit.id);
        if (hit.id == FLOOR) {
            albedo = floorColor(p);
            reflectivity = floorReflectivity;
        } else {
            albedo = objectColor[hit.id];
            reflectivity = objectReflectivity;
        }
        if (reflectionsEnabled == 0) {
            reflectivity = 0.0;
        }
        if (materialIor > 0.0 && refractionsEnabled == 1) {
            reflectivity = 0.0;
        }
        if (bounce >= bounces) {
            reflectivity = 0.0;
        }

        bool handleRefraction = refractionsEnabled == 1 && materialIor > 0.0;
        bool entering = dot(rd, hit.normal) < 0.0;
        if (handleRefraction && entering) {
            vec3 nEntry = interfaceNormal(rd, hit.normal);
            float bias = surfaceBias(hit.id);
            float fresnelEntry = schlickFresnel(rd, nEntry, materialIor);

            vec3 rdInside = refractRay(rd, hit.normal, 1.0, materialIor);
            if (dot(rdInside, rdInside) < 1e-8) {
                color += weight * throughput * fresnelEntry * specularOnly(p, nEntry, -rd);
                weight *= fresnelEntry;
                ro = p + reflect(rd, nEntry) * bias;
                rd = reflect(rd, nEntry);
            } else {
                color += weight * throughput * fresnelEntry * specularOnly(p, nEntry, -rd);
                throughput *= transmissionTint(materialIor);

                vec3 originInside = p + rdInside * bias;
                Hit exitHit = intersectObjectWorld(hit.id, originInside, rdInside, NO_HIT, bias);
                if (exitHit.id == NO_OBJECT) {
                    ro = originInside;
                    rd = rdInside;
                } else {
                    vec3 pExit = originInside + rdInside * exitHit.t;
                    vec3 nExit = interfaceNormal(rdInside, exitHit.normal);
                    float fresnelExit = schlickFresnel(rdInside, nExit, materialIor);
                    color += weight * throughput * (1.0 - fresnelEntry) * fresnelExit *
                        specularOnly(pExit, nExit, -rdInside);

                    vec3 rdOutside = refractRay(rdInside, exitHit.normal, materialIor, 1.0);
                    if (dot(rdOutside, rdOutside) < 1e-8) {
                        weight *= (1.0 - fresnelEntry) * fresnelExit;
                        rd = reflect(rdInside, nExit);
                        ro = pExit + rd * bias;
                    } else {
                        weight *= (1.0 - fresnelEntry) * (1.0 - fresnelExit);
                        ro = pExit + rdOutside * bias;
                        rd = rdOutside;
                    }
                }
            }

            if (weight < MIN_WEIGHT) {
                break;
            }
        } else if (handleRefraction && !entering) {
            vec3 nExit = interfaceNormal(rd, hit.normal);
            float fresnel = schlickFresnel(rd, nExit, materialIor);
            vec3 refracted = refractRay(rd, hit.normal, materialIor, 1.0);

            color += weight * throughput * fresnel * specularOnly(p, nExit, -rd);

            float bias = surfaceBias(hit.id);
            if (dot(refracted, refracted) < 1e-8) {
                weight *= fresnel;
                rd = reflect(rd, nExit);
                ro = p + rd * bias;
            } else {
                weight *= (1.0 - fresnel);
                ro = p + refracted * bias;
                rd = refracted;
            }

            if (weight < MIN_WEIGHT) {
                break;
            }
        } else if (bounce >= bounces) {
            color += weight * throughput * shade(p, n, -rd, albedo);
            break;
        } else {

        color += weight * throughput * (1.0 - reflectivity) * shade(p, n, -rd, albedo);
        weight *= reflectivity;
        if (weight < MIN_WEIGHT) break;

        ro = p + n * SURFACE_OFFSET;
        rd = reflect(rd, n);
        }

    }

    outputColor = vec4(min(color, vec3(1.0)), 1.0);
}
