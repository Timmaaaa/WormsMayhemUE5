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

		// --- P2.3 Level 2: Ironclad Foundry (Industrie-Festung) ---

		/** Stahlträger-Bereiche deterministisch generieren. */
		bool EvalSteelBeam(const FVector& WorldPos, const FWormIslandParams& Params)
		{
			if (Params.IslandType != 1)
			{
				return false;
			}

			// Stahlträger nur unterhalb der Festungs-Oberfläche (Festung ist flach, Z ~ 200-600).
			if (WorldPos.Z < 200.0f || WorldPos.Z > 800.0f)
			{
				return false;
			}

			// Deterministischer Hash für Stahlträger-Platzierung.
			const int32 VoxelX = FMath::RoundToInt(WorldPos.X / WormsVoxel::VoxelSize);
			const int32 VoxelY = FMath::RoundToInt(WorldPos.Y / WormsVoxel::VoxelSize);
			const int32 VoxelZ = FMath::RoundToInt(WorldPos.Z / WormsVoxel::VoxelSize);
			const float Hash = static_cast<float>(HashCoord(VoxelX, VoxelY, VoxelZ, Params.Seed + 500)) / 4294967295.0f;

			return Hash < Params.SteelBeamDensity;
		}

		/** Schacht-Positionen deterministisch generieren (senkrechte Löcher). */
		bool EvalShaft(const FVector& WorldPos, const FWormIslandParams& Params)
		{
			if (Params.IslandType != 1)
			{
				return false;
			}

			// Schächte nur in der Festungs-Zone.
			if (WorldPos.Z < 100.0f || WorldPos.Z > 900.0f)
			{
				return false;
			}

			// Zentrale Schächte bei X=0, Y=0 und versetzt.
			const float Radial = FMath::Sqrt(WorldPos.X * WorldPos.X + WorldPos.Y * WorldPos.Y);
			if (Radial > Params.IslandRadius * 0.6f)
			{
				return false;
			}

			// 3 Schächte: zentral + 2 versetzte.
			const float Shaft1Dist = FMath::Abs(WorldPos.X) + FMath::Abs(WorldPos.Y); // Zentraler Schacht.
			const float Shaft2Dist = FMath::Abs(WorldPos.X - 400.0f) + FMath::Abs(WorldPos.Y); // Versetzt.
			const float Shaft3Dist = FMath::Abs(WorldPos.X + 400.0f) + FMath::Abs(WorldPos.Y); // Versetzt.

			const int32 MinDist = FMath::Min(Shaft1Dist, FMath::Min(Shaft2Dist, Shaft3Dist));
			return MinDist < Params.ShaftWidth * WormsVoxel::VoxelSize;
		}

		/** Explosive Fässer deterministisch generieren. */
		bool EvalBarrelSpawn(const FVector& WorldPos, const FWormIslandParams& Params)
		{
			if (Params.IslandType != 1)
			{
				return false;
			}

			// Fässer nur auf Etagen (Z in 200-800).
			if (WorldPos.Z < 200.0f || WorldPos.Z > 800.0f)
			{
				return false;
			}

			// Fässer nicht in Schächten oder Stahlträgern.
			if (EvalShaft(WorldPos, Params) || EvalSteelBeam(WorldPos, Params))
			{
				return false;
			}

			// Deterministischer Hash für Fass-Platzierung.
			const int32 VoxelX = FMath::RoundToInt(WorldPos.X / WormsVoxel::VoxelSize);
			const int32 VoxelY = FMath::RoundToInt(WorldPos.Y / WormsVoxel::VoxelSize);
			const int32 VoxelZ = FMath::RoundToInt(WorldPos.Z / WormsVoxel::VoxelSize);
			const float Hash = static_cast<float>(HashCoord(VoxelX, VoxelY, VoxelZ, Params.Seed + 1000)) / 4294967295.0f;

			// Fässer seltener als Stahlträger (z.B. 10% Wahrscheinlichkeit).
			return Hash < 0.1f;
		}

		// --- P2.3 Level 3: Obsidian Caldera (Vulkan-Krater) ---

		/** Obsidian-Bögen deterministisch generieren (zerbrechliche Bögen über dem Abgrund). */
		bool EvalObsidianArch(const FVector& WorldPos, const FWormIslandParams& Params)
		{
			if (Params.IslandType != 2)
			{
				return false;
			}

			// Obsidian-Bögen nur über dem Krater-Abgrund (Z < LavaHeight).
			if (WorldPos.Z >= Params.LavaHeight)
			{
				return false;
			}

			// Bögen nur in der Nähe des Krater-Rands (nicht im Zentrum).
			const float Radial = FMath::Sqrt(WorldPos.X * WorldPos.X + WorldPos.Y * WorldPos.Y);
			if (Radial < Params.IslandRadius * 0.3f)
			{
				return false; // Zentrum ist zu tief für Bögen.
			}

			// Deterministischer Hash für Bogen-Platzierung.
			const int32 VoxelX = FMath::RoundToInt(WorldPos.X / WormsVoxel::VoxelSize);
			const int32 VoxelY = FMath::RoundToInt(WorldPos.Y / WormsVoxel::VoxelSize);
			const int32 VoxelZ = FMath::RoundToInt(WorldPos.Z / WormsVoxel::VoxelSize);
			const float Hash = static_cast<float>(HashCoord(VoxelX, VoxelY, VoxelZ, Params.Seed + 2000)) / 4294967295.0f;

			return Hash < Params.ObsidianArchDensity;
		}
	}

	float EvalIslandSurfaceHeight(float WorldX, float WorldY, const FWormIslandParams& Params)
	{
		const float EffectiveX = Params.bMirrorSymmetry ? FMath::Abs(WorldX) : WorldX;

		// P2.3 Level 3: Obsidian Caldera (Vulkan-Krater mit tiefem Zentrum).
		if (Params.IslandType == 2)
		{
			const float Radial = FMath::Sqrt(EffectiveX * EffectiveX + WorldY * WorldY) / FMath::Max(1.0f, Params.IslandRadius);

			// Krater-Struktur: Tiefer im Zentrum, hoeher am Rand.
			const float Falloff = 1.0f - FMath::Square(FMath::Clamp(Radial, 0.0f, 1.0f));
			float Height = 800.0f * Falloff - 600.0f * (1.0f - Falloff);

			// Ausserhalb des Radius absinken lassen.
			const float Edge = 1.0f - Falloff;
			Height -= Edge * Edge * Params.EdgeSinkDepth;

			// Krater-Zentrum: Sehr tief (Lava drin). Muss NACH dem Edge-Sink
			// greifen, damit das Zentrum garantiert unter dem Rand bleibt.
			if (Radial < 0.4f)
			{
				Height = FMath::Min(Height, Params.LavaHeight + 100.0f); // Knapp ueber Lava.
			}

			return Height;
		}

		// P2.3 Level 2: Industrie-Festung (flache Plattform, keine Inselkette).
		if (Params.IslandType == 1)
		{
			const float Radial = FMath::Sqrt(EffectiveX * EffectiveX + WorldY * WorldY) / FMath::Max(1.0f, Params.IslandRadius);

			// Flache Festungs-Plattform (Basis 200, Basis-Peak 800).
			const float Falloff = 1.0f - FMath::Square(FMath::Clamp(Radial, 0.0f, 1.0f));
			float Height = 200.0f + 600.0f * Falloff;

			// Etagen-Struktur: horizontale Plattformen innerhalb der Festungshoehe.
			const int32 NumFloors = FMath::Max(1, Params.FortressFloors);
			const float FloorHeight = 150.0f;
			for (int32 FloorIdx = 0; FloorIdx < NumFloors; ++FloorIdx)
			{
				const float FloorZ = 200.0f + FloorIdx * FloorHeight;
				if (Falloff > 0.3f)
				{
					Height = FMath::Max(Height, FloorZ);
				}
			}
			Height = FMath::Min(Height, 800.0f); // Hartes Limit: Festung bleibt flach.

			// Ausserhalb des Radius absinken lassen.
			const float Edge = 1.0f - Falloff;
			Height -= Edge * Edge * Params.EdgeSinkDepth;

			return Height;
		}

		// P2.3: Inselkette — mehrere Inseln versetzt anordnen.
		float MaxHeight = -FLT_MAX;
		const float IslandWorldRadius = Params.IslandRadius;

		for (int32 IslandIdx = 0; IslandIdx < Params.IslandCount; ++IslandIdx)
		{
			// Insel-Zentren entlang X-Achse versetzt.
			const float IslandCenterX = (IslandIdx - (Params.IslandCount - 1) * 0.5f) * Params.IslandSpacing;
			const float LocalX = EffectiveX - IslandCenterX;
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
		const FVector EffectivePos(Params.bMirrorSymmetry ? FMath::Abs(WorldPos.X) : WorldPos.X, WorldPos.Y, WorldPos.Z);
		const float Height = EvalIslandSurfaceHeight(EffectivePos.X, EffectivePos.Y, Params);
		float Density = (EffectivePos.Z - Height) / WormsVoxel::VoxelSize;

		// Optionale Brücken zwischen benachbarten Inseln (bei IslandCount > 1 und BridgeCount > 0).
		if (Params.BridgeCount > 0 && Params.IslandCount > 1 && Density > 0.0f)
		{
			const float BridgeZ = Params.PeakHeight * 0.35f;
			const float BridgeHalfThickness = 50.0f;
			const float BridgeHalfWidth = 100.0f;
			if (FMath::Abs(EffectivePos.Z - BridgeZ) < BridgeHalfThickness && FMath::Abs(EffectivePos.Y) < BridgeHalfWidth)
			{
				const float MaxBridgeX = (Params.IslandCount - 1) * 0.5f * Params.IslandSpacing;
				if (FMath::Abs(EffectivePos.X) <= MaxBridgeX)
				{
					Density = FMath::Min(Density, -1.0f);
				}
			}
		}

		// Optionale Höhlen/Tunnel im Inneren der Insel.
		if (Params.CavernDensity > 0.0f && Density < -0.5f)
		{
			const float CavernNoise = ValueNoise(EffectivePos, Params.NoiseFrequency * 2.2f, Params.Seed + 303);
			const float Threshold = 1.0f - FMath::Clamp(Params.CavernDensity, 0.0f, 1.0f) * 0.55f;
			if (CavernNoise > Threshold)
			{
				Density = FMath::Max(Density, (CavernNoise - Threshold) * 4.0f);
			}
		}

		return Density;
	}

	int32 EvalIslandMaterialId(const FVector& WorldPos, const FWormIslandParams& Params)
	{
		const FVector EffectivePos(Params.bMirrorSymmetry ? FMath::Abs(WorldPos.X) : WorldPos.X, WorldPos.Y, WorldPos.Z);
		if (EvalIslandDensity(EffectivePos, Params) > WormsVoxel::DensitySolidThreshold)
		{
			return 0; // Luft (inkl. Höhlen)
		}

		// P2.3 Level 3: Obsidian Caldera (Material-IDs 0=Luft, 9=Obsidian).
		if (Params.IslandType == 2)
		{
			const float Height = EvalIslandSurfaceHeight(EffectivePos.X, EffectivePos.Y, Params);
			const float Depth = Height - EffectivePos.Z;

			if (Depth < 0.0f)
			{
				return 0; // Luft (oberhalb der Krater-Oberfläche)
			}

			// Obsidian-Bögen (Material-ID 9, zerbrechlich).
			if (EvalObsidianArch(EffectivePos, Params))
			{
				return 9; // Obsidian (Material-ID 9, zerbrechlich).
			}

			// Krater-Rand: Rock (Material-ID 3, griffig für Rope).
			return 3;
		}

		// P2.3 Level 2: Industrie-Festung (Material-IDs 0=Luft, 6=Stahl, 7=Fass, 8=Schacht).
		if (Params.IslandType == 1)
		{
			const float Height = EvalIslandSurfaceHeight(EffectivePos.X, EffectivePos.Y, Params);
			const float Depth = Height - EffectivePos.Z;

			if (Depth < 0.0f)
			{
				return 0; // Luft (oberhalb der Festungs-Oberfläche)
			}

			// Schächte (Material-ID 8, Luft in Festung).
			if (EvalShaft(EffectivePos, Params))
			{
				return 0; // Schacht = Luft (löchrig).
			}

			// Stahlträger (Material-ID 6, bAllowRopeAttach=false).
			if (EvalSteelBeam(EffectivePos, Params))
			{
				return 6; // Stahl (Material-ID 6, kein Rope-Attach).
			}

			// Explosive Fässer (Material-ID 7, wird in GameMode als Prop gespawnt).
			if (EvalBarrelSpawn(EffectivePos, Params))
			{
				return 7; // Fass (Material-ID 7, wird als AWormDestructibleProp gespawnt).
			}

			// Restliche Festung: Rock (Material-ID 3, griffig für Rope).
			return 3;
		}

		const float Height = EvalIslandSurfaceHeight(EffectivePos.X, EffectivePos.Y, Params);
		const float Depth = Height - EffectivePos.Z; // Abstand unter Oberfläche (>0 = unter der Oberfläche)

		if (Depth < 0.0f)
		{
			// Brücke zwischen Inseln: Dirt/Wood (Material-ID 2)
			return 2;
		}

		// P2.3: Palm-Props auf Gras-Oberfläche.
		if (Depth < 2.0f && EvalPalmSpawn(EffectivePos, Params))
		{
			return 5; // Palm (Material-ID 5, wird in GameMode als Prop gespawnt)
		}

		// Schichtung basierend auf Tiefe unter der Oberfläche (100% zerstörbar, kein Bedrock):
		// 0..2 Voxel: Grass (Oberfläche)
		// 2..6 Voxel: Dirt
		// >=6 Voxel: Rock
		const float DepthInVoxels = Depth / WormsVoxel::VoxelSize;

		if (DepthInVoxels < 2.0f)
		{
			return 1; // Grass
		}
		else if (DepthInVoxels < 6.0f)
		{
			return 2; // Dirt
		}
		else
		{
			return 3; // Rock (komplett zerstörbar)
		}
	}
}