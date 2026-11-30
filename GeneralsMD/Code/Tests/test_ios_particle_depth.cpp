// The GPU particle draw shader reads the scene depth for soft particles with Load only.  SDL_shadercross
// sorts such a texture into a class of its own on Metal, where slot 0 collides with the sprite array's
// slot 0 and the pipeline is refused ("cannot reserve 'texture' resource location at index 0"), so the
// particles fall back to the CPU.  On iOS the SDL text reads it through the draw pass's point sampler.
#include "GeneralsMD/Code/GameEngineDevice/Source/W3DDevice/GameClient/ParticleGpuShader.cpp"

#include <stdio.h>

static int failures = 0;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); ++failures; } } while (0)

int main()
{
	const std::string text = ParticleGpuShader::Sdl(ParticleGpuShader::Program::DrawPixel);
	const auto has = [&](const char * piece) { return text.find(piece) != std::string::npos; };
	CHECK(has("Texture2DArray Sprites : register(t0, space2);"));
	CHECK(has("SamplerState Linear : register(s0, space2);"));
#if defined(ZH_PLATFORM_IOS)
	CHECK(!has("SceneDepth.Load("));
	CHECK(has("Texture2D SceneDepth : register(t1, space2);"));
	CHECK(has("SamplerState SceneDepth_Texel_Sampler : register(s1, space2);"));
	CHECK(has("SceneDepth_Texel(int2(position.xy))"));
	CHECK(!has("register(s7"));
	const size_t declaration = text.find("Texture2D SceneDepth : register(");
	const size_t helper = text.find("float4 SceneDepth_Texel(");
	const size_t use = text.find("SceneDepth_Texel(int2(");
	CHECK(declaration < helper && helper < use);
#else
	CHECK(has("SceneDepth.Load(int3(position.xy, 0))"));	// off iOS the text is as it was
#endif
	if (failures) { fprintf(stderr, "%d failed\n", failures); return 1; }
	printf("ok\n");
	return 0;
}
