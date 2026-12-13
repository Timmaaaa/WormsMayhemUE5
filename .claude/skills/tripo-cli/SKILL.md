---
name: tripo-cli
description: Generate, rig, animate, convert and import 3D models with Tripo through ue-mcp's tripo tool. Use when the user wants a 3D asset made with Tripo, asks about Tripo credits or tasks, or wants an AI-generated character in Unreal.
---

# Tripo through ue-mcp

This plugin runs tripo-cli 0.11.2, pinned in its package, so nothing needs installing. Every `tripo ...` command in the guide below is a call to `tripo(action="cli", args=[...])` with the words after `tripo` as the array: `tripo balance` is `tripo(action="cli", args=["balance"])`, and `tripo task get <id>` is `tripo(action="cli", args=["task","get","<id>"])`. The plugin adds `--json`, `--yes` and `--no-open` to every command and returns the parsed JSON result. Relative paths resolve against `<project>/Saved/Tripo`, so pass absolute paths.

- Sign in with `tripo(action="cli", args=["login","--region","ov","--no-wait"])` (`cn` for the China site), or set `TRIPO_API_KEY` in the ue-mcp server environment. Then check with `tripo(action="cli", args=["doctor"])`.
- To get a model into Unreal, use `tripo(action="generate", prompt="...")`. It spends credits, so call it with `dryRun=true` first: the dry run returns the exact settings and the credit estimate for nothing, and the same call without `dryRun` generates. Without options it runs `tripo make` with `--model H3.1` (the cheapest model the CLI can price), GLB output, `-p pbr=false`, `--for anim` and a rig (`rig-check`, then `rig` with `spec=unreal` and `out_format=glb`); there is no convert step. It never picks a premium model, `texture_quality=detailed` or `geometry_quality=detailed`; pass `model` or `params` for those, only when the user asks. `format="fbx"` adds `convert:fbx` as the last step, but the conversion has produced tiny scale and cracked meshes that the same task as GLB did not, so leave it off unless FBX is required. The raw GLB and `preview.png` are saved under the job folder, and the result lists their paths, the settings used, the credits and when Tripo's download links expire (about 8 days). The result imports the model with `asset(action="import_model")`; when that cannot run it still returns success with `status="generated"` and the `importCall` to make next. A pending result names the `generate(resume=...)` call that finishes the import.
- Prefer a loadout when the subject is known: `generate(loadout="humanoid" | "creature" | "prop" | "hero-prop" | "environment", ...)` applies a bundle of model, face limit, rig and import settings, and options in the call override it field by field. `tripo(action="loadouts")` lists them for free with their resolved settings, including any the project defines under `ue-mcp.pluginConfig.tripo.loadouts` in the project's config. The dry run and every result say which loadout or option each setting came from. Built-ins use the cheapest model and standard texture quality, so a premium setting still needs an explicit option.
- **This overrides rule 7 of the Tripo guide below ("default to P2").** Through this plugin, generate defaults to H3.1 and the cheap settings (no PBR, standard texture quality, no `geometry_quality`). Use P2 only when the user asks for it, with `model="P2"`. Do not pass `--model P2` to `tripo(action="cli")` or switch generate to P2 on your own.
- `segmentHint="poncho, body"` separates garments after generation: it runs `mesh smartsegment` (55 credits at list price) on the raw GLB, then rigs the segmented model. Plain `mesh segment` fused a poncho that smartsegment separated. It is off by default and cannot be combined with `task` or `then`.
- `fitTo={ referenceMesh, targetSkeleton, targetHeight?, pieceNodes?, destination?, namePrefix?, replaceExisting? }` fits the rigged model onto a project skeleton after rigging, through core's `asset(fit_rigged_mesh_to_skeleton)` in place of `asset(import_model)`, so the character plays the project's animations. It costs 0 credits, and the dry run lists it as a step. `targetHeight` is `"match"` (default, the reference mesh's height), `"source"` or cm. `pieceNodes` (`{ Body: ["tripo_part_0"], Hair: ["tripo_part_3"] }`) splits the model into meshes named by GLB node or material slot (`Material_tripo_part_N`), never by smartsegment label, since labels are tied to no part; omit it for one mesh named `SKM_<name>`. To split by parts whose numbers you do not know yet, generate without `pieceNodes`, read the parts' bounds in `parts`, then run the result's `fit.call` again with `pieceNodes`. The result's `fit` has `assets` per piece, `finalHeightCm` and the `report` (`jointErrorSummary.maxErrorCm`, `unmatchedWeightGroups`, `placedBones`). It needs ue-mcp 1.4.16-beta.16 or later; when the fit cannot run, the rigged model is imported as it is, with a warning and the ready `fitCall`. It needs `rig=true` and works as a loadout field.
- `creditEstimate.credits` is the total for every step the job runs: generation as the CLI prices it, plus smartsegment (55), rig (25), retarget (10 per animation), texture and convert at Tripo's list prices. `creditEstimate.steps` prices each step; a step with no known price has `credits: null, unpriced: true`, and then the total is a minimum and the message says so. Quote the total to the user, not the generation price. The finished result's `creditsBreakdown` names each billed task's step beside its estimate.
- A model file already on disk goes straight to `asset(action="import_model", filePath=..., kind="skeletal")`.
- The cli action stops a command after `timeoutSec` (default 300). For long jobs pass `--no-wait`, then `["task","watch","<id>","--download"]`. `tripo mcp` and `tripo update` are not available through the plugin.
- Ignore the guide's install, `TRIPO_CLIENT_APP` and `TRIPO_DISTRIBUTION_CHANNEL` instructions; the plugin handles the binary.

## Making turnaround images

A character turnaround goes to `tripo(action="generate", views={front: ..., left: ..., back: ..., right: ...})`, or to `images` with files named by view. Generate prepares the views first, and `tripo(action="prepare_images", views={...})` does the same for free so the files can be checked before credits are spent. Files go to the job folder as lossless PNGs named `front.png`, `left.png`, `back.png` and `right.png`, which is how the CLI reads each view; originals are never changed. `prepareImages=false` sends them as they are.

Marked (Tripo) are Tripo's own guidance; the rest is what the preparation step does or what the plugin recommends.

- Format and size (Tripo): PNG, at least 1024 px, about 1600 px on the long edge recommended, 256 px minimum, 20 MB maximum. Preparation refuses a view under 256 px or over 20 MB, and warns below 1024 px.
- Framing (Tripo): the subject at 70-85% of the frame, centered, with margin on every side. Check the margin on width, not only height, so the fingertips of a T-pose keep clear space. Preparation targets 75% in the limiting dimension and warns when a subject touches the source edge.
- Pose (Tripo): T-pose when rigging is the priority, A-pose for cloth. Use the same pose in every view, limbs separated from the torso, and a neutral face.
- Consistency (Tripo): the same canvas and scale in every view, head and feet aligned across views, left and right as true mirrors, and the same details in every view. Preparation applies one scale and one baseline to all views, which assumes the views were drawn at the same scale; it warns when their source sizes differ.
- Background and light (Tripo): a plain white or light gray background, even diffuse light, no cast or ground shadows, and a level camera, ideally orthographic.
- Views (Tripo): front is required, two views are the minimum and four are recommended. Name the files by view.
- Style: a stylized reference gives stylized output, but expect the texture to come back smoother.
- Checking results: inspect the raw GLB (the result's `glb` path) before any conversion. Change one variable at a time, and pass a fixed seed (`params=["model_seed=123"]`) to compare runs.

## After import

These come from a project's character and cloth work, observed in its editor and files unless marked unverified.

- Tripo models are 1 m tall (100 cm in Unreal) and face +X. Scale and turn them to match the project's characters before comparing them with the mannequin or placing them beside it.
- A `spec=unreal` rig has the mannequin's bone names but not its bone frames. The project's mannequin animations therefore twist on it, and it cannot join the mannequin skeleton as it is. Fit the mesh to the project skeleton (generate's `fitTo`, or `asset(action="fit_rigged_mesh_to_skeleton")` on a model already on disk), or retarget the animations with an IK Retargeter, before playing them.
- A rigged, segmented character costs 120 credits: 40 for generation (the `humanoid` loadout from a turnaround), 55 for smartsegment and 25 for the rig. The dry run's estimate includes all three.
- Inspect the raw GLB (scale in cm, part count, cracks, one fused shell or separate parts) before any conversion. Tripo's FBX convert caused tiny scale and cracks that the same task as GLB did not have.
- Tripo's auto-skin puts garment weight on arm bones (one poncho had 48% on them). Cloth input follows the skinned pose, so a garment that hangs from the shoulders balloons or spikes when the arms move, even with simulation off. Reweight such garments to the clavicles, spine and neck, and check that the share on arm bones is 0, before any clothing data is made.
- Tripo's auto physics asset had 12 bodies with no clavicle, neck or lower-arm bodies. Its radii looked large for a 100 cm character (unverified: the capsules were not visualized). Look at them before tuning cloth.
- The Unreal section index is not the Tripo part number. Read the material of each section: one poncho was section 4 and section 3 was the head, and binding to the wrong section is silent.
- smartsegment's labels (`segmentation.labels`) are not in part order: for "hair, head, shirt, arms, hands, leggings, feet", `tripo_part_2` was the feet and `tripo_part_4` the shirt. The result's `parts` gives each part's node, material, bounds (meters, Y up), vertex and triangle counts, with `label` null; assign labels from the bounds (hair highest, feet lowest, arms widest) before acting on a part.
- Garments need to be their own part and their own material section to simulate, so use `segmentHint` when generation fuses them. A double-walled garment balloons and clips when simulated as it is; the route below simulates a single-layer sheet in its place.

## Garments as cloth

Generated garments are often double-walled: two sheets a short way apart that simulate separately. Simulate a single-layer sheet built from the garment and let it drive the thick garment you render. Needs ue-mcp 1.4.16-beta.13 or later. Every call below is a core ue-mcp action on the imported SkeletalMesh; each action's schema names its mesh parameter.

1. Generate with `segmentHint` (for example `"poncho, body"`) so each garment comes out as its own part and its own section. Find the garment's section by its material, not by the Tripo part number.
2. Check the skin weights: `asset(action="read_skeletal_mesh_weight_report", sectionIndex=<garment>, boneGroups=...)` gives each bone's share of the garment's weight. If the arms carry any of it, move it to the clavicles, spine and neck with `asset(action="restrict_skeletal_mesh_influences", sectionIndex=<garment>, allowedBones=[...], includeChildBones=...)`; `restore_skeletal_mesh_snapshot` undoes it.
3. Check penetration: `asset(action="measure_section_penetration", garmentSection=<garment>, bodySections=[...])`, and push the garment out with `asset(action="offset_section_outward", ...)` when vertices are inside the body.
4. Check the collision bodies: `animation(action="check_physics_asset_fit", garmentSection=<garment>)` lists bodies that are too large or too small and the bones that carry garment weight with no body, each with a capsule for `animation(action="add_physics_asset_body")`. `animation(action="capture_physics_asset_bodies")` renders them over the mesh.
5. Measure the double walls: `asset(action="measure_section_layers", garmentSection=<garment>)` returns `doubleWalledShare` and `doubleWalledAreaShare`.
6. Build the sheet: `asset(action="build_garment_proxy_section", garmentSection=<garment>, bodySections=[...])`. Run it with `dryRun=true` first. A sheet that misses a quality threshold is refused, nothing is written, and the result carries its report under `quality`, with `quality.checks` saying which check failed and the `max*`/`min*` parameter that loosens it. A passing sheet becomes a new render section; `remove_skeletal_mesh_section` removes it.
7. Create clothing from the sheet: `asset(action="create_clothing_from_section", lodIndex=0, sectionIndex=<sheet>, removeFromMesh=true, physicsAssetPath=...)`. The sheet stops rendering and becomes the simulated proxy.
8. Proxy-drive the render garment: `asset(action="bind_cloth_to_section", lodIndex=0, sectionIndex=<garment>, clothingAsset=<the new asset's name>)`. The result's `clothMappingVertexCount` is how many render vertices the proxy drives; it should match the garment section's vertex count.

Paint the sheet's max distance with `asset(action="set_cloth_weight_map")` and read it back with `read_cloth_weight_map`. `remove_clothing_asset` undoes step 7.

---

# Tripo CLI Skill

**Bundled with tripo-cli 0.11.2.**

- PBR is off by default: an omitted `pbr` is sent as `false` on 3D generation (presets included) and on `texture`. Add `-p pbr=true` only when the user explicitly asks for PBR; it also applies to `--then texture` steps that don't set `pbr`.
- Display aliases `H3.1`, `H3.0`, `H2.5`, `P1.0`, `P2.0` (case-insensitive) normalize before validation; unknown 3D/image model IDs fail locally.
- `make` validates deterministic later steps before uploading or generating.
- Plan cards and `--dry-run` JSON (`generation_credits_estimate`) show the official list-price estimate for the generation step; P1, legacy models and `--then` chain steps are **not estimated**, which never means zero credits.
- Do not interpret `valid=true` as a quotation or proof that arbitrary passthrough fields are supported. Check warnings and the normalized payload: unsupported P-series fields are removed with warnings, not sent to the API.
- Image model `chat_image_1` is retired and rejected; `chat_image_1.5` is still valid until its retirement on 2026-12-01 (the CLI warns until then and rejects it afterwards).
- Never automatically swap models and resubmit a paid task.
- Without an explicit user choice, quadruped rigs use `rig-v2.5`; other body types keep v3.0. Chains apply that default after rig-check, including `--for anim`. A standalone `tripo anim rig` does not infer the body type: save the original model task id (the check changes `@last`), run `tripo anim check`, inspect it with `tripo task get <check_task_id> --json`, then rig the original model with the recommended `--rig-type`. An explicit rig model always wins.

You (an AI coding agent) can generate production-ready 3D assets with the `tripo` CLI.
One command turns a text prompt or an image into local files: a 3D model (glb/fbx/stl/...), a `preview.png` render, and a `task.json` record.

When the calling host is known, set `TRIPO_CLIENT_APP` to its actual name
(`codex`, `workbuddy`, `zcode`, `kimi`, `deepseek`, `claude`, `cursor`, or `chatgpt`) on each
CLI command, including every command in a pipeline. Do not guess from the model,
API key, account region, or an earlier call. Set `TRIPO_DISTRIBUTION_CHANNEL` only
when a packaged plugin provides it; a standalone CLI install is not a plugin.
These values are per-call metadata, never account-profile settings.

## Install & auth

```bash
npm install -g tripo-cli        # or: npx tripo-cli ...
export TRIPO_API_KEY=tsk_...    # highest-priority auth; no interaction needed
                                # (PowerShell: $env:TRIPO_API_KEY = "tsk_...")
                                # China-site key? also export TRIPO_REGION=cn (env keys default to ov)
tripo doctor                    # verify key, network, balance
```

If there is no key, run the device login **yourself** — it works without a TTY.
First ask the human which Tripo site their account is on, and do not guess: the
login only works on the site it was started for.

- `cn` — China mainland site developers.tripo3d.com (phone/SMS sign-in, Alipay)
- `ov` — international site developers.tripo3d.ai (email sign-in, Stripe)
- no account yet: mainland China → `cn`, everywhere else → `ov`

```bash
tripo login --region <cn|ov> --no-wait    # the site the human named
```

It prints a verification URL and a one-time code and exits at once. Relay the
URL and code to the human and tell them: sign in on that page first if it asks
(sign-up gives free credits), enter the code, pick an API key if the account has
several (one is created automatically if there are none), click Authorize. When
they say it is done, run the same command again: it finishes the login with that
same code (`"status":"logged_in"`), or answers `"status":"pending"` if they have
not authorized yet. Without `--no-wait` the command itself waits for the approval
(up to ~15 minutes); if it gets cut off, rerunning resumes the same code. The
key is then saved locally; never ask the human to paste a key into the chat. If
the code expires (exit 3), just run the same command again; if the human says
the page is the wrong site, rerun with the other `--region`.

Regions (ov = international, cn = China mainland) share one CLI: `tripo login --key tsk_...` auto-detects which region the key belongs to. Already logged into the wrong site? `tripo login --region <other>` replaces the active profile's key and region. On exit code 3 (auth), run `tripo doctor` — it diagnoses key-vs-region mismatches and prints the exact fix (`tripo config set region cn|ov`).

## Behavior rules (read first)

1. **`tripo make` is synchronous and blocking.** It prints a plan card on stderr (one numbered line per API call: endpoint, purpose, args), then submits, polls, downloads artifacts, and exits. In a TTY it asks "Run this plan?" first; `--yes` (auto-enabled when headless) skips the prompt but still prints the card. Wait for the process to finish and read the final JSON from stdout. Do NOT re-implement polling, do NOT add your own timeout shorter than 15 minutes, do NOT stop just because you saw a task_id in the logs.
2. **stdout is the contract; stderr is commentary.** With `--json` (auto-enabled when piped), every result command prints exactly one JSON line on stdout (`docs`/`completion` print text, `mcp` speaks JSON-RPC). Progress/logs go to stderr.
3. **Artifacts are local files.** The result JSON has `output_dir`, `model_file`, `preview`. Look at `preview.png` to judge quality. Ask the human before re-rolling: `tripo redo` submits a new paid task at once, with no plan card and no confirmation.
4. **Exit codes are stable** — branch on them:
   - 0 success · 1 unexpected error · 2 usage/params · 3 auth · 4 insufficient credits (stop at once: do not retry, resubmit with other params/models, or run other paid commands; give the human the top-up link from `suggestion` — or `tripo topup` — and wait until they confirm) · 5 content policy
   - 6 task failed (credits auto-refunded; on `timeout` it is still running — `tripo task watch <id>`, never redo)
   - 7 network: a failed submit is never resent and may already exist — check `tripo balance` before re-running. If the task succeeded but its download failed, the error JSON carries `task_id` — run `tripo task get <task_id> --download`, never re-make.
   - 8 not found · 9 rate limit (retry with backoff)
5. **Never invent parameters.** Unknown `--param key=value` pairs pass through to the API; stick to documented ones. The full parameter/model/preset reference from the official API docs is bundled: `tripo docs --topic commands/generate` (3D + image generation) and `tripo docs --topic commands/process` (texture/convert/rig/retarget/mesh) — read those instead of browsing the website.
6. **Validate before spending: `--dry-run --json`.** `make` prints normalized `steps[].payload`, `warnings` and `errors` with zero network calls and no credits; `tripo model texture ... --dry-run --json` does the same for a standalone texture request, including one with a `texture_prompt` object. For an existing generated task where the user requests PBR without guidance, `make <task_id> --then texture:pbr=true --dry-run --json` also works. Other `generate`, `model`, `anim` and `mesh` commands do not support this flag. Local validation failures exit 2; `valid=true` does not verify remote resources or guarantee server acceptance. Fix errors and review parameter adjustments with the user; disclose offline limitations and unestimated execution costs, get confirmation, then execute the planned command. Details: `tripo docs --topic commands/make` and `commands/process`.
7. **For 3D generation, default to P2; change generation models only through an explicit parameter.**
   - The CLI and both regional MCP servers default every 3D generation to `P2-20260801`, including all `--for` presets. Prompt wording, geometry options and face budgets never select a different model.
   - Explicit `--model` wins over `-p model=<string>`. `tripo ai` uses `-p model=<string>` for this override. Use the user's requested model; do not let a scenario or an expert suggestion replace it.
   - Use an explicit `--model H3.1` for H-only features such as `smart_low_poly`, `generate_parts` or `geometry_quality`. P2 keeps its face limits (48–50000 triangles; 48–25000 with quad); invalid limits fail rather than switch models. Unsupported parameters are removed with warnings, so review the normalized plan before execution.
   - P2 costs 100–130 credits per generation by texture tier; relay the plan estimate and get confirmation before spending. P1 and legacy models have no local estimate.
   - Aliases normalize to dated wire values (`tripo-p2` → `P2-20260801`). Every generation request explicitly includes the resolved `model`; the raw API requires it, so do not rely on an upstream default. Alias and capability details: `tripo docs --topic commands/generate`.
   - Keep the confirmed generation model explicit when moving from a plan to the execution request. This rule applies only to 3D generation. Rigging has its own defaults: `v2.5-20260210` for quadruped, `v3.0-20260909` otherwise; respect an explicit user choice and never reuse the generation model for rigging. Texture and other processing capabilities keep their own model defaults.

## The one command you usually need

```bash
tripo make "a medieval knight, T-pose" --for game-mobile --json --yes
tripo make concept.png --for print --json --yes
tripo make front.png back.png --json --yes                # 2-4 views → multiview
tripo make <task_id> --then texture:pbr=true --dry-run --json  # plan PBR on an existing task without guidance
tripo make @last --then convert:fbx --json --yes          # continue from last task
```

- For an imported mesh, supply `texture_prompt`. For later PBR, reuse the original reference when available with `tripo model texture <task_id> -p pbr=true -p 'texture_prompt={"image":"<file_token>"}' --json`; without guidance, use the `make --then texture` preflight above. `--then` cannot carry the guidance object. Nested image references take URLs, file tokens or local paths; write local files as `./concept.png`, absolute or `~/` paths: they are uploaded first (as in `tripo mcp --toolset full`) and a missing one fails the preflight. Preflight with `--dry-run --json` (rule 6) and confirm the plan before executing. Re-texturing regenerates textures and keeps geometry.
- `--for` scenario presets: `film` `print` `game-mobile` `game-pc` `ar-web` `anim` `toy` all default to P2; use `--model` to select another model explicitly.
- `--then` chain steps: `texture convert rig-check rig retarget segment complete decimate uv`
  - step args: `convert:format=FBX,texture_size=2048` (bare value = primary arg: `convert:fbx`, `decimate:5000`)
- Output JSON: `{"task_id","type","status","credits_consumed","output_dir","files",["model_file"],["source_model_file"],["preview"],["normalize_scale"],["chain"],["credits_breakdown"]}` — with `--then`, `credits_consumed` is the **total** for the run and `credits_breakdown` itemizes every task (`[{task_id,type,credits_consumed}]`, generation first)
  - `-n 2`–`-n 4` prints `{"candidates":[<one result per candidate>],"chain":[...],"credits_consumed","credits_breakdown"}` instead; a candidate whose download failed carries `download_error` (exit 7)
  - `normalize_scale` appears when the input was a model file / URL: the import rescaled it (final size = original size × normalize_scale; `1` = untouched) and nothing scales it back — divide by it to recover the original size

## Pipes (composing steps yourself)

Downstream commands read the upstream task from stdin:

```bash
tripo make humanoid.png --json | tripo anim rig --model rig-v3.0 --json | tripo anim retarget --param animation=preset:walk --json
```

If an upstream command fails or prints no task, the downstream submits nothing and exits with the upstream's exit code (or 2). Without a terminal on stdin, process commands never fall back to `@last`; pass the input explicitly.

## Other commands

| command | purpose |
| --- | --- |
| `tripo task get/watch <id> --download` | inspect / block on / download an existing task |
| `tripo balance` / `tripo usage` | credits: `{"balance","frozen"}` / recent spend |
| `tripo models` | accepted model ids per capability, defaults and aliases (local, no API call) |
| `tripo redo [@last]` | same request, new seed |
| `tripo view [@last]` | (humans) open a local 3D preview; agents read `preview.png` instead |
| `tripo files upload <path>` | get a `file_token` |
| `tripo batch run manifest.yaml` | bulk jobs, resumable; no plan card, so estimate and confirm first (`commands/batch` § Cost) |
| `tripo mcp` | run as an MCP server (tools: tripo_make, tripo_task_get, tripo_task_wait, tripo_balance, tripo_history; `--toolset full`: the hosted Tripo MCP tools plus tripo_download) |
| `tripo docs --topic commands/<name>` | print detailed docs for any command |

## Detailed docs in this package

- `commands/` — one file per command with every flag and parameter
  - model versions · H series (`tripo-v3.x`) · P series (`tripo-p1`, `tripo-p2`) · alias → wire value · GA / Legacy status · quad → `commands/generate` § "Models & Versions" (also the P Series endpoint entry points)
- `examples/` — copy-paste recipes per scenario (game/print/animation/...)
- `common-errors.md` — error table with fixes

Print any of them: `tripo docs --topic examples/game-asset`.
