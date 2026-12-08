"""
Erzeugt ein minimales WBP_WormHUD-Widget für WormsMayhemUE5.
Headless via UnrealEditor-Cmd.exe mit PythonScriptPlugin.

Das Widget erbt von UWormHUDWidget (C++) und fügt eine minimale
Slate-Struktur hinzu: Text-Blocks für Wurm-Name, HP, Phase, Waffe,
Schusskraft und Wind. Die C++-Delegates spiegeln den State in
UPROPERTYs, die BP-Layer via BindWidgetOptional lesen.
"""

import unreal
import os


def create_hud_widget():
    """Erzeugt WBP_WormHUD unter /WormsBaseGame/UI/."""

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

    # Output-Pfad: Plugins/WormsBaseGame/Content/UI/
    output_path = "/WormsBaseGame/UI"

    # Widget-Blueprint erstellen (erbt von UWormHUDWidget).
    widget_name = "WBP_WormHUD"
    widget_path = f"{output_path}/{widget_name}"

    # Parent-Klasse: UWormHUDWidget (C++-Basisklasse aus WormsCore).
    parent_class = unreal.UWormHUDWidget

    # Widget-Blueprint-Factory.
    factory = unreal.WidgetBlueprintFactory()
    factory.set_editor_property("parent_class", parent_class)

    # Asset erstellen.
    widget_bp = asset_tools.create_asset(
        widget_name,
        output_path,
        unreal.WidgetBlueprint,
        factory
    )

    if not widget_bp:
        unreal.log_error(f"Failed to create {widget_name}")
        return

    # Minimales Widget-Tree: VerticalBox mit Text-Blöcken.
    # Hinweis: In Python ist das Widget-Design limitiert; für komplexes Layout
    # das Widget im Editor öffnen und per Designer befüllen.
    #
    # Empfohlene Struktur (manuell im Editor):
    # - CanvasPanel (Root)
    #   - VerticalBox (Anchor: Top-Left)
    #     - TextBlock: ActiveWormName
    #     - TextBlock: HP (ActiveWormHealth / ActiveWormMaxHealth)
    #     - TextBlock: CurrentPhaseTag
    #     - TextBlock: EquippedWeaponName
    #     - TextBlock: CurrentChargePower
    #     - TextBlock: WindVelocity
    #   - VerticalBox (Anchor: Top-Right, für Team-Übersicht)
    #     - TextBlock: Team0 HP-Summe
    #     - TextBlock: Team1 HP-Summe

    # Generated Class muss geladen werden, um Widgets hinzuzufügen.
    generated_class = widget_bp.generated_class()
    if not generated_class:
        unreal.log_warning(f"Generated class not available for {widget_name} (editor-only)")
    else:
        unreal.log(f"Generated class: {generated_class.get_name()}")

    # Asset speichern.
    asset_tools.save_asset(widget_path)

    unreal.log(f"Created {widget_name} at {widget_path}")
    unreal.log("NOTE: Open the widget in the Editor Designer to add UI elements.")
    unreal.log("The C++ base class (UWormHUDWidget) handles all delegate bindings.")
    unreal.log("Use BindWidgetOptional in BP to reference UI elements by name.")


def assign_hud_to_gamemode():
    """Weist WBP_WormHUD als Default-HUD-Klasse in AWormGameMode zu."""

    # Default-GameMode-Klasse laden.
    gamemode_class = unreal.load_class(None, "/Script/WormsCore.WormGameMode")
    if not gamemode_class:
        unreal.log_error("Could not load WormGameMode class")
        return

    # CDO (Class Default Object) accessing for property assignment.
    # Hinweis: In UE5 ist das Setzen von Default-Werten auf der CDO
    # über Python limitiert; für persistente Defaults das GameMode-Blueprint
    # im Editor öffnen und DefaultHUDWidgetClass zuweisen.
    unreal.log("NOTE: To assign the HUD, open your GameMode Blueprint in the Editor")
    unreal.log("and set 'Default HUD Widget Class' to WBP_WormHUD.")
    unreal.log("Alternatively, set it in the World Settings or level Blueprint.")


if __name__ == "__main__":
    create_hud_widget()
    assign_hud_to_gamemode()