#pragma once

#include "CoreMinimal.h"

namespace WormsIsland
{
	/** Parameter der prozeduralen Test-Insel (deterministisch, ohne globalen Zustand). */
	struct FWormIslandParams
	{
		/** Inselradius in cm; am Rand sinkt das Terrain unter Null ab. */
		float IslandRadius = 1600.0f;
		/** Spitzenhöhe im Zentrum in cm. */
		float PeakHeight = 400.0f;
		/** Amplitude der Noise-Hügel in cm. */
		float NoiseAmplitude = 120.0f;
		/** Basis-Frequenz des Noise in 1/cm. */
		float NoiseFrequency = 1.0f / 600.0f;
		/** Tiefe, um die das Terrain außerhalb des Radius absinkt (cm). */
		float EdgeSinkDepth = 512.0f;
		/** Seed für das Value-Noise. */
		int32 Seed = 1337;
	};

	/**
	 * Vorzeichenbehaftete Dichte der Insel-SDF: negativ = fest, positiv = leer.
	 * Entspricht der Konvention von UWormVoxelChunkComponent (unterhalb
	 * DensitySolidThreshold = fest); positive Werte entfernt Material (Krater-kompatibel).
	 */
	WORMSCORE_API float EvalIslandDensity(const FVector& WorldPos, const FWormIslandParams& Params);

	/** Geländehöhe (Z in cm) an einer gegebenen (X, Y)-Position; deterministisch. */
	WORMSCORE_API float EvalIslandSurfaceHeight(float WorldX, float WorldY, const FWormIslandParams& Params);

	/** Material-ID für eine Weltposition (0=Luft, 1=Grass, 2=Dirt, 3=Rock, 4=Bedrock). */
	WORMSCORE_API int32 EvalIslandMaterialId(const FVector& WorldPos, const FWormIslandParams& Params);
}