// A texture read only with Load is sorted by SDL_shadercross into a texture class of its own on Metal,
// where slot 0 collides with sampled texture 0 and the program is refused ("cannot reserve 'texture'
// resource location at index 0"; soft particles, water foam).  On iOS the SDL3 retarget gives such a
// texture a sampler and reads it at the texel's centre (sdl3target.h, sample_texel_fetches).
#include "sdl3target.h"

#include <stdio.h>
#include <string>

static int failures = 0;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); ++failures; } } while (0)

static bool has(const std::string & text, const char * piece) { return text.find(piece) != std::string::npos; }

int main()
{
	// The soft particle program's shape: a sampled stage texture and the scene depth read by texel fetch.
	{
		std::string hlsl =
			"Texture2D Texture0 : register(t0);\n"
			"SamplerState Sampler0 : register(s0);\n"
			"Texture2D SceneDepth : register(t7);\n"
			"\n"
			"float soft_particle_fade(float4 position, float half_width)\n"
			"{\n"
			"    float scene = SceneDepth.Load(int3(position.xy, 0)).r;\n"
			"    return scene * half_width;\n"
			"}\n"
			"float4 main() : SV_Target\n"
			"{\n"
			"    return Texture0.Sample(Sampler0, float2(0.5, 0.5));\n"
			"}\n";
		const bool ok = SDL3_Shader_Retarget(hlsl, false);
#if defined(ZH_PLATFORM_IOS)
		CHECK(ok);
		CHECK(!has(hlsl, "SceneDepth.Load("));
		CHECK(has(hlsl, "SceneDepth_Texel(int2(position.xy)).r"));
		CHECK(has(hlsl, "SamplerState SceneDepth_Texel_Sampler : register(s7, space2);"));
		CHECK(has(hlsl, "Texture2D SceneDepth : register(t7, space2);"));
		CHECK(has(hlsl, "SceneDepth.GetDimensions(width, height);"));
		CHECK(has(hlsl, "SceneDepth.SampleLevel(SceneDepth_Texel_Sampler, (float2(texel) + 0.5) / float2(width, height), 0.0)"));
		// The sampled texture is untouched, and the helper comes after the texture's declaration.
		CHECK(has(hlsl, "Texture0.Sample(Sampler0,"));
		CHECK(hlsl.find("float4 SceneDepth_Texel(") > hlsl.find("Texture2D SceneDepth : register("));
		CHECK(hlsl.find("float4 SceneDepth_Texel(") < hlsl.find("float soft_particle_fade("));
#else
		CHECK(ok);
		CHECK(has(hlsl, "SceneDepth.Load(int3(position.xy, 0))"));	// off iOS the text is as it was
#endif
	}
#if defined(ZH_PLATFORM_IOS)
	// Three-part int3, expressions with commas of their own, and the program's own sampler at the slot.
	{
		std::string hlsl =
			"Texture2D Heights : register(t3);\n"
			"SamplerState HeightSampler : register(s3);\n"
			"float4 main() : SV_Target\n"
			"{\n"
			"    float a = Heights.Load(int3(clamp(at.x, 0, last.x), y, 0)).r;\n"
			"    float b = Heights.Load(int3(int2(floor(texel)), 0)).g;\n"
			"    return float4(a, b, 0, 1);\n"
			"}\n";
		CHECK(SDL3_Shader_Retarget(hlsl, false));
		CHECK(has(hlsl, "Heights_Texel(int2(clamp(at.x, 0, last.x), y)).r"));
		CHECK(has(hlsl, "Heights_Texel(int2(int2(floor(texel)))).g"));
		CHECK(has(hlsl, "Heights.SampleLevel(HeightSampler,"));
		CHECK(!has(hlsl, "Heights_Texel_Sampler"));	// the program's own sampler is reused, not a second one at s3
	}
	// A texture that is also sampled, a name that only ends in a texture's, and a Load that is not a
	// plain texel fetch are left alone.
	{
		std::string hlsl =
			"Texture2D Both : register(t1);\n"
			"SamplerState BothSampler : register(s1);\n"
			"Texture2D Odd : register(t2);\n"
			"float4 main() : SV_Target\n"
			"{\n"
			"    float a = Both.Load(int3(p, 0)).r + Both.Sample(BothSampler, uv).r;\n"
			"    float b = Odd.Load(int3(p, 1)).r;\n"
			"    float c = MyOdd.Load(int3(p, 0)).r;\n"
			"    return float4(a, b, c, 1);\n"
			"}\n";
		CHECK(SDL3_Shader_Retarget(hlsl, false));
		CHECK(has(hlsl, "Both.Load(int3(p, 0))"));
		CHECK(has(hlsl, "Odd.Load(int3(p, 1))"));
		CHECK(has(hlsl, "MyOdd.Load(int3(p, 0))"));
		CHECK(!has(hlsl, "Both_Texel"));
	}
	// Two textures read by Load: each gets its own helper, at its own slot.
	{
		std::string hlsl =
			"Texture2D First : register(t6);\n"
			"Texture2D Second : register(t7);\n"
			"float4 main() : SV_Target\n"
			"{\n"
			"    return First.Load(int3(a, 0)) + Second.Load(int3(b, 0));\n"
			"}\n";
		CHECK(SDL3_Shader_Retarget(hlsl, false));
		CHECK(has(hlsl, "First_Texel(int2(a)) + Second_Texel(int2(b))"));
		CHECK(has(hlsl, "SamplerState First_Texel_Sampler : register(s6, space2);"));
		CHECK(has(hlsl, "SamplerState Second_Texel_Sampler : register(s7, space2);"));
	}
#endif
	if (failures) { fprintf(stderr, "%d failed\n", failures); return 1; }
	printf("ok\n");
	return 0;
}
