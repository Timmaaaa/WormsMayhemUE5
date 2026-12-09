#include "Voxel/WormIslandGenerator.h"
#include "Voxel/WormVoxelChunkComponent.h"

namespace WormsIsland
{
	namespace
	{
		uint32 HashCoord(int32 X, int32 Y, int32 Z, int32 Seed)
		{
			uint32 H = static_cast<uint32>(X) * 1973u
				+ static_cast<uint32>(Y) * 9277u
				+ static_cast<uint32>(Z) * 26699u
				+ static_cast<uint32>(Seed) * 7919u;
			H ^= H >> 13;
			H *= 1274126177u;
			H ^= H >> 16;
			return H;
		}

		float NoiseCorner(int32 X, int32 Y, int32 Z, int32 Seed)
		{
			return static_cast<float>(HashCoord(X, Y, Z, Seed)) / 4294967295.0f;
		}

		float SmoothStep(float T)
		{
			return T * T * (3.0f - 2.0f * T);
		}

		/** Trilineares Value-Noise; liefert Werte in 0..1. */
		float ValueNoise(const FVector& P, float Frequency, int32 Seed)
		{
			const FVector Scaled = P * Frequency;
			const int32 BX = FMath::FloorToInt(Scaled.X);
			const int32 BY = FMath::FloorToInt(Scaled.Y);
			const int32 BZ = FMath::FloorToInt(Scaled.Z);
			const float FX = SmoothStep(Scaled.X - BX);
			const float FY = SmoothStep(Scaled.Y - BY);
			const float FZ = SmoothStep(Scaled.Z - BZ);

			const float C000 = NoiseCorner(BX, BY, BZ, Seed);
			const float C100 = NoiseCorner(BX + 1, BY, BZ, Seed);
			const float C010 = NoiseCorner(BX, BY + 1, BZ, Seed);
			const float C110 = NoiseCorner(BX + 1, BY + 1, BZ, Seed);
			const float C001 = NoiseCorner(BX, BY, BZ + 1, Seed);
			const float C101 = NoiseCorner(BX + 1, BY, BZ + 1, Seed);
			const float C011 = NoiseCorner(BX, BY + 1, BZ + 1, Seed);
			const float C111 = NoiseCorner(BX + 1, BY + 1, BZ + 1, Seed);

			const float XY0 = FMath::Lerp(FMath::Lerp(C000, C100, FX), FMath::Lerp(C010, C110, FX), FY);
			const float XY1 = FMath::Lerp(FMath::Lerp(C001, C101, FX), FMath::Lerp(C011, C111, FX), FY);
			return FMath::Lerp(XY0, XY1, FZ);
		}

		/** P2.3: Palm-Positionen deterministisch generieren. */
		bool EvalPalmSpawn(const FVector& WorldPos, const FWormIslandParams& Params)
		{
			if (Params.PalmDensity <= 0.0f)
			{
				return false;
			}

			// Deterministischer Hash pro Voxel-Zelle.
			const int32 VoxelX = FMath::RoundToInt(WorldPos.X / WormsVoxel::VoxelSize);
			const int32 VoxelY = FMath::RoundToInt(WorldPos.Y / WormsVoxel::VoxelSize);
			const int32 VoxelZ = FMath::RoundToInt(WorldPos.Z / WormsVoxel::VoxelSize);
			const float Hash = static_cast<float>(HashCoord(VoxelX, VoxelY, VoxelZ, Params.Seed)) / 4294967295.0f;

			return Hash < Params.PalmDensity;
		}
	}

	float EvalIslandSurfaceHeight(float WorldX, float WorldY, const FWormIslandParams& Params)
	{
		// P2.3: Inselkette — mehrere Inseln versetzt anordnen.
		float MaxHeight = -FLT_MAX;
		const float IslandWorldRadius = Params.IslandRadius;

		for (int32 IslandIdx = 0; IslandIdx < Params.IslandCount; ++IslandIdx)
		{
			// Insel-Zentren entlang X-Achse versetzt.
			const float IslandCenterX = (IslandIdx - (Params.IslandCount - 1) * 0.5f) * Params.IslandSpacing;
			const float LocalX = WorldX - IslandCenterX;
			const float Radial = FMath::Sqrt(LocalX * LocalX + WorldY * WorldY) / FMath::Max(1.0f, IslandWorldRadius);

			// 1 im Zentrum, 0 am und jenseits des Radius.
			const float Falloff = 1.0f - FMath::Square(FMath::Clamp(Radial, 0.0f, 1.0f));

			// Zwei Oktaven, normalisiert auf -1..1.
			const FVector SamplePos(LocalX, WorldY, 0.0);
			float Noise = ValueNoise(SamplePos, Params.NoiseFrequency, Params.Seed)
				+ 0.5f * ValueNoise(SamplePos, Params.NoiseFrequency * 2.13f, Params.Seed + 101);
			Noise = (Noise / 1.5f - 0.5f) * 2.0f;

			// Höhenvarianz pro Insel (deterministisch per Seed).
			const float IslandHeightOffset = (IslandIdx * 137) % 100 * 0.01f * Params.HeightVariance;

			float Height = (Params.PeakHeight + IslandHeightOffset) * Falloff + Params.NoiseAmplitude * Noise * Falloff;

			// Ausserhalb des Radius absinken lassen, damit Chunks dort leer bleiben.
			const float Edge = 1.0f - Falloff;
			Height -= Edge * Edge * Params.EdgeSinkDepth;

			MaxHeight = FMath::Max(MaxHeight, Height);
		}

		return MaxHeight;
	}

	float EvalIslandDensity(const FVector& WorldPos, const FWormIslandParams& Params)
	{
		const float Height = EvalIslandSurfaceHeight(WorldPos.X, WorldPos.Y, Params);
		return (WorldPos.Z - Height) / WormsVoxel::VoxelSize;
	}

	int32 EvalIslandMaterialId(const FVector& WorldPos, const FWormIslandParams& Params)
	{
		const float Height = EvalIslandSurfaceHeight(WorldPos.X, WorldPos.Y, Params);
		const float Depth = Height - WorldPos.Z; // Abstand unter Oberfläche (>0 = unter der Oberfläche)

		if (Depth < 0.0f)
		{
			return 0; // Luft (oberhalb der Oberfläche)
		}

		// P2.3: Palm-Props auf Gras-Oberfläche.
		if (Depth < 2.0f && EvalPalmSpawn(WorldPos, Params))
		{
			return 5; // Palm (Material-ID 5, wird in GameMode als Prop gespawnt)
		}

		// Schichtung basierend auf Tiefe unter der Oberfläche:
		// 0..2 Voxel: Grass (Oberfläche)
		// 2..6 Voxel: Dirt
		// 6..12 Voxel: Rock
		// >12 Voxel oder Z < -300: Bedrock (unzerstörbarer Kern)
		const float DepthInVoxels = Depth / WormsVoxel::VoxelSize;

		if (WorldPos.Z < -300.0f)
		{
			return 4; // Bedrock-Sockel
		}

		if (DepthInVoxels < 2.0f)
		{
			return 1; // Grass
		}
		else if (DepthInVoxels < 6.0f)
		{
			return 2; // Dirt
		}
		else if (DepthInVoxels < 12.0f)
		{
			return 3; // Rock
		}
		else
		{
			return 4; // Bedrock (tiefer Kern)
		}
	}
}