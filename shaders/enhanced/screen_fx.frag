#version 460
#include "common.glsl"
#include "post_filter.glsl"
#include "lens_mapping.glsl"
#include "lens_filter.glsl"

layout(push_constant) uniform PassPush {
    uvec4 ids;
    vec4 f0;
    vec4 f1;
    vec4 f2;
    mat4 m;
} pass;

layout(location = 0) in vec2 in_uv;
layout(location = 0) out vec4 out_color;

vec3 SampleScreen(uint source, vec2 uv) {
    vec3 color;
    if (pass.f0.x > 0.0) {
        vec2 size = ImgSize(source);
        color = vec3(LensSample(source,uv,size,1.42,0),
                     LensSample(source,uv,size,1.275,1),
                     LensSample(source,uv,size,1.12,2));
        color = SrgbEncode(max(color,vec3(0.0)));
    } else {
        color = ImgFetch(source, clamp(ivec2(uv*ImgSize(source)), ivec2(0), ivec2(ImgSize(source))-1)).rgb;
    }
    return color;
}

void main() {
    uint source=pass.ids.x;
    if (pass.f2.w > 2.5) {
        vec2 size = ImgSize(source);
        vec2 texel = 1.0 / size;
        vec2 dir = vec2(pass.f2.x, pass.f2.y) * texel * (pass.f2.z * (size.y / 1080.0));
        vec3 acc = Img(source, SMP_LINEAR_CLAMP, in_uv).rgb;
        float wsum = 1.0;
        const int N = 12;
        for (int i = 1; i <= N; ++i) {
            float t = float(i) / float(N);
            float w = exp(-t * t * 1.6);
            vec2 off = dir * t;
            acc += (Img(source, SMP_LINEAR_CLAMP, clamp(in_uv + off, 0.0, 1.0)).rgb +
                    Img(source, SMP_LINEAR_CLAMP, clamp(in_uv - off, 0.0, 1.0)).rgb) * w;
            wsum += 2.0 * w;
        }
        out_color = vec4(acc / wsum, 1.0);
        return;
    }
    if (pass.f2.w > 0.5) {
        vec2 size = ImgSize(source);
        vec2 texel = 1.0 / size;
        vec2 dir = (pass.f2.w < 1.5) ? vec2(texel.x, 0.0) : vec2(0.0, texel.y);
        float sigma = max(pass.f2.z * (size.y / 1080.0), 0.15);
        float inv2s2 = 0.5 / (sigma * sigma);
        vec3 acc = Img(source, SMP_LINEAR_CLAMP, in_uv).rgb;
        float wsum = 1.0;
        for (int i = 1; i <= 6; ++i) {
            float fi = float(i);
            float w = exp(-fi * fi * inv2s2);
            vec2 off = dir * fi;
            acc += (Img(source, SMP_LINEAR_CLAMP, clamp(in_uv + off, 0.0, 1.0)).rgb +
                    Img(source, SMP_LINEAR_CLAMP, clamp(in_uv - off, 0.0, 1.0)).rgb) * w;
            wsum += 2.0 * w;
        }
        out_color = vec4(acc / wsum, 1.0);
        return;
    }
    vec3 color=SampleScreen(source,in_uv);
    if (pass.f2.x > 0.001) {
        vec2 size = ImgSize(source);
        vec2 texel = 1.0 / size;
        vec2 d = in_uv * 2.0 - 1.0;
        float r = length(d);
        vec2 ca_off = d * (pow(clamp(r, 0.0, 1.5), 1.45) * pass.f2.x * (size.y / 1080.0)) * texel;
        vec3 c_ca;
        c_ca.r = Img(source, SMP_LINEAR_CLAMP, clamp(in_uv + ca_off, 0.0, 1.0)).r;
        c_ca.g = color.g;
        c_ca.b = Img(source, SMP_LINEAR_CLAMP, clamp(in_uv + ca_off * 0.55, 0.0, 1.0)).b;
        color = c_ca;
    }
    if (pass.f2.y > 0.001) {
        vec2 vd = (in_uv * 2.0 - 1.0) * vec2(1.0, 0.90);
        float vr2 = dot(vd, vd);
        float vig = 1.0 - clamp(vr2 * 0.48, 0.0, 0.92) * clamp(pass.f2.y, 0.0, 1.0);
        vig = mix(vig, 1.0, smoothstep(0.93, 1.0, min(color.r, min(color.g, color.b))));
        color *= vig * mix(1.0, vig, 0.45);
    }
    float sharpen_amt = pass.f1.x * (1.0 - clamp(pass.f2.z * 1.5, 0.0, 1.0));
    if(sharpen_amt>0.0) {
        vec2 texel=1.0/ImgSize(source);
        vec3 a=SampleScreen(source,in_uv+vec2(-texel.x,0));
        vec3 b=SampleScreen(source,in_uv+vec2(texel.x,0));
        vec3 c=SampleScreen(source,in_uv+vec2(0,-texel.y));
        vec3 d=SampleScreen(source,in_uv+vec2(0,texel.y));
        vec3 lo=min(color,min(min(a,b),min(c,d))), mx=max(color,max(max(a,b),max(c,d)));
        vec3 sharpened=color+(color-(a+b+c+d)*.25)*sharpen_amt;
        vec3 ceiling=(frame.hdr_output.x > 0.5)?mx+(mx-lo)*.1:min(vec3(1),mx+(mx-lo)*.1);
        color=clamp(sharpened,max(vec3(0),lo-(mx-lo)*.1),ceiling);
    }
    if(pass.f1.y<=0.0||pass.f2.z>0.001) {
        out_color=vec4(color,1.0);
        return;
    }
    vec3 seed = fract(vec3(gl_FragCoord.xyx) * vec3(0.1031, 0.1030, 0.0973));
    seed += dot(seed, seed.yxz + 33.33);
    float noise = fract((seed.x + seed.y) * seed.z) - 0.5;
    color += noise / 255.0;
    out_color = vec4(pass.f1.z > 0.0 ? max(color, vec3(0.0)) : clamp(color, 0.0, 1.0), 1.0);
}
