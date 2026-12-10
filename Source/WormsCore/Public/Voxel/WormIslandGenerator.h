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

		// --- P2.3: Level 1 "Sunbleached Atoll" ---

		/** Anzahl Inseln in der Inselkette (1 = Einzelinsel, >1 = Archipel). */
		int32 IslandCount = 1;

		/** Abstand zwischen Insel-Zentren (cm). */
		float IslandSpacing = 2400.0f;

		/** Varianz der Insel-Höhen (cm) — für Hügelketten. */
		float HeightVariance = 80.0f;

		/** Palm-Häufigkeit (0..1) — 0.3 = 30% der Oberfläche. */
		float PalmDensity = 0.3f;

		/** Holzbrücken zwischen Inseln (anzahl). */
		int32 BridgeCount = 0;

		/** Höhlen-/Tunnel-Dichte (0..1, 0 = keine Höhlen). */
		float CavernDensity = 0.0f;

		/** X-Achsen-Spiegelung für faire Multiplayer-Karten. */
		bool bMirrorSymmetry = false;

		// --- P2.3 Level 2: Ironclad Foundry (Industrie-Festung) ---

		/** Insel-Typ: 0=Natuerlich (Tropeninsel), 1=Industrie-Festung (Ironclad Foundry). */
		int32 IslandType = 0;

		/** Anzahl Etagen der Industrie-Festung (Level 2: 3-4 Stockwerke). */
		int32 FortressFloors = 3;

		/** Dichte der Stahltraeger (0..1, hoeher = mehr Traeger). */
		float SteelBeamDensity = 0.4f;

		/** Schacht-Breite in Voxeln (Level 2: enge senkrechte Schachte). */
		int32 ShaftWidth = 2;

		/** Explosive Fässer pro Etag (Level 2: viele explodierende Props). */
		int32 ExplosiveBarrelsPerFloor = 5;

		// --- P2.3 Level 3: Obsidian Caldera (Vulkan-Krater) ---

		/** Lava-Höhe in cm (Level 3: tödliche Lava-Ebene im Krater). */
		float LavaHeight = -300.0f;

		/** Obsidian-Bogen-Dichte (0..1, hoeher = mehr zerbrechliche Bögen). */
		float ObsidianArchDensity = 0.3f;

		/** Windböen-Stärke (cm/s, Level 3: starke plötzliche Windstöße). */
		float WindGustStrength = 200.0f;

		/** Sudden-Death-Lava-Anstieg pro Turn (cm, Level 3: früher + schneller). */
		float LavaRisePerTurn = 250.0f;
	};

	/**
	 * Vorzeichenbehaftete Dichte der Insel-SDF: negativ = fest, positiv = leer.
	 * Entspricht der Konvention von UWormVoxelChunkComponent (unterhalb
	 * DensitySolidThreshold = fest); positive Werte entfernt Material (Krater-kompatibel).
	 */
	WORMSCORE_API float EvalIslandDensity(const FVector& WorldPos, const FWormIslandParams& Params);

	/** Geländehöhe (Z in cm) an einer gegebenen (X, Y)-Position; deterministisch. */
	WORMSCORE_API float EvalIslandSurfaceHeight(float WorldX, float WorldY, const FWormIslandParams& Params);

	/** Material-ID für eine Weltposition (0=Luft, 1=Grass, 2=Dirt, 3=Rock, 5=Palm, 6=Steel, 7=Barrel, 9=Obsidian). */
	WORMSCORE_API int32 EvalIslandMaterialId(const FVector& WorldPos, const FWormIslandParams& Params);
}