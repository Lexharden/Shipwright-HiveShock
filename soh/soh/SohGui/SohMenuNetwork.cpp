#include <ship/Context.h>

#include "SohMenu.h"
#include <soh/Notification/Notification.h>
#include "SohGui.hpp"
#include "soh/OTRGlobals.h"
#include "soh/util.h"
#include <soh/Network/Sail/Sail.h>
#include <soh/Network/CrowdControl/CrowdControl.h>
#include <soh/Network/HiveShock/HiveShock.h>
#include <soh/Network/HiveShock/HiveShockUpdater.h>
#include "soh/SohGui/UIWidgets.hpp"

namespace SohGui {

extern std::shared_ptr<SohMenu> mSohMenu;
using namespace UIWidgets;

// Greys out the widgets that do nothing while "Use Enemy Limits" is off.
static void DisableWithoutHiveShockLimits(WidgetInfo& info) {
    if (!CVarGetInteger(CVAR_REMOTE_HIVESHOCK("UseLimits"), 1)) {
        info.options->disabled = true;
        info.options->disabledTooltip = "Turned off by \"Use Enemy Limits\".";
    }
}

void SohMenu::AddMenuNetwork() {
    // Add Network Menu
    AddMenuEntry("Network", CVAR_SETTING("Menu.NetworkSidebarSection"));
    WidgetPath path;

    // Sail
    path = { "Network", "Sail", SECTION_COLUMN_1 };
    AddSidebarEntry("Network", path.sidebarName, 3);

    AddWidget(path,
              "Sail is a networking protocol designed to facilitate remote "
              "control of the Ship of Harkinian client. It is intended to "
              "be utilized alongside a Sail server, for which we provide a "
              "few straightforward implementations on our GitHub. The current "
              "implementations available allow integration with Twitch chat "
              "and SAMMI Bot, feel free to contribute your own!\n"
              "\n"
              "Click this button to copy the link to the Sail Github "
              "page to your clipboard.",
              WIDGET_TEXT);
    AddWidget(path, ICON_FA_CLIPBOARD "##Sail", WIDGET_BUTTON)
        .Callback([](WidgetInfo& info) {
            ImGui::SetClipboardText("https://github.com/HarbourMasters/sail");
            Notification::Emit({
                .message = "Copied to clipboard",
            });
        })
        .Options(ButtonOptions().Tooltip("https://github.com/HarbourMasters/sail"));
    AddWidget(path, "Host & Port", WIDGET_CUSTOM).CustomFunction([](WidgetInfo& info) {
        ImGui::BeginDisabled(Sail::Instance->isEnabled || CVarGetInteger(CVAR_SETTING("DisableChanges"), 0));
        ImGui::Text("%s", info.name.c_str());
        CVarInputString("##HostSail", CVAR_REMOTE_SAIL("Host"),
                        InputOptions()
                            .Color(THEME_COLOR)
                            .PlaceholderText("127.0.0.1")
                            .DefaultValue("127.0.0.1")
                            .Size(ImVec2(ImGui::GetFontSize() * 15, 0))
                            .LabelPosition(LabelPositions::None));
        ImGui::SameLine();
        ImGui::Text(":");
        ImGui::SameLine();
        CVarInputInt("##PortSail", CVAR_REMOTE_SAIL("Port"),
                     InputOptions()
                         .Color(THEME_COLOR)
                         .PlaceholderText("43384")
                         .DefaultValue("43384")
                         .Size(ImVec2(ImGui::GetFontSize() * 5, 0))
                         .LabelPosition(LabelPositions::None));
        ImGui::EndDisabled();
    });
    AddWidget(path, "Enable##Sail", WIDGET_BUTTON)
        .PreFunc([](WidgetInfo& info) {
            std::string host = CVarGetString(CVAR_REMOTE_SAIL("Host"), "127.0.0.1");
            uint16_t port = CVarGetInteger(CVAR_REMOTE_SAIL("Port"), 43384);
            info.options->disabled = !(!SohUtils::IsStringEmpty(host) && port > 1024 && port < 65535);
            if (Sail::Instance->isEnabled) {
                info.name = "Disable##Sail";
            } else {
                info.name = "Enable##Sail";
            }
        })
        .Callback([](WidgetInfo& info) {
            if (Sail::Instance->isEnabled) {
                CVarClear(CVAR_REMOTE_SAIL("Enabled"));
                Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
                Sail::Instance->Disable();
            } else {
                CVarSetInteger(CVAR_REMOTE_SAIL("Enabled"), 1);
                Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
                Sail::Instance->Enable();
            }
        });
    AddWidget(path, "Connecting...##Sail", WIDGET_TEXT).PreFunc([](WidgetInfo& info) {
        info.isHidden = !Sail::Instance->isEnabled;
        if (Sail::Instance->isConnected) {
            info.name = "Connected##Sail";
        } else {
            info.name = "Connecting...##Sail";
        }
    });

    path.sidebarName = "Crowd Control";
    AddSidebarEntry("Network", path.sidebarName, 3);
    path.column = SECTION_COLUMN_1;

    AddWidget(path, "About Crowd Control", WIDGET_SEPARATOR_TEXT);
    AddWidget(path,
              "Crowd Control is a platform that allows viewers to interact "
              "with a streamer's game in real time.\n"
              "\n"
              "Please head over to www.crowdcontrol.live for more information!",
              WIDGET_TEXT);

    AddWidget(path, "Connect to Crowd Control", WIDGET_SEPARATOR_TEXT);
    AddWidget(path, "Host & Port", WIDGET_CUSTOM).CustomFunction([](WidgetInfo& info) {
        ImGui::BeginDisabled(CrowdControl::Instance->isEnabled || CVarGetInteger(CVAR_SETTING("DisableChanges"), 0));
        ImGui::Text("%s", info.name.c_str());
        CVarInputString("##HostCrowdControl", CVAR_REMOTE_CROWD_CONTROL("Host"),
                        InputOptions()
                            .Color(THEME_COLOR)
                            .PlaceholderText("127.0.0.1")
                            .DefaultValue("127.0.0.1")
                            .Size(ImVec2(ImGui::GetFontSize() * 15, 0))
                            .LabelPosition(LabelPositions::None));
        ImGui::SameLine();
        ImGui::Text(":");
        ImGui::SameLine();
        CVarInputInt("##PortCrowdControl", CVAR_REMOTE_CROWD_CONTROL("Port"),
                     InputOptions()
                         .Color(THEME_COLOR)
                         .PlaceholderText("43384")
                         .DefaultValue("43384")
                         .Size(ImVec2(ImGui::GetFontSize() * 5, 0))
                         .LabelPosition(LabelPositions::None));
        ImGui::EndDisabled();
    });
    AddWidget(path, "Enable##CrowdControl", WIDGET_BUTTON)
        .PreFunc([](WidgetInfo& info) {
            std::string host = CVarGetString(CVAR_REMOTE_CROWD_CONTROL("Host"), "127.0.0.1");
            uint16_t port = CVarGetInteger(CVAR_REMOTE_CROWD_CONTROL("Port"), 43384);
            info.options->disabled = !(!SohUtils::IsStringEmpty(host) && port > 1024 && port < 65535);
            if (CrowdControl::Instance->isEnabled) {
                info.name = "Disable##CrowdControl";
            } else {
                info.name = "Enable##CrowdControl";
            }
        })
        .Callback([](WidgetInfo& info) {
            if (CrowdControl::Instance->isEnabled) {
                CVarClear(CVAR_REMOTE_CROWD_CONTROL("Enabled"));
                Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
                CrowdControl::Instance->Disable();
            } else {
                CVarSetInteger(CVAR_REMOTE_CROWD_CONTROL("Enabled"), 1);
                Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
                CrowdControl::Instance->Enable();
            }
        });
    AddWidget(path, "Connecting...", WIDGET_TEXT).PreFunc([](WidgetInfo& info) {
        info.isHidden = !CrowdControl::Instance->isEnabled;
        if (CrowdControl::Instance->isConnected) {
            info.name = "Connected";
        } else {
            info.name = "Connecting...";
        }
    });
    AddWidget(path, "Additional Settings", WIDGET_SEPARATOR_TEXT);
    AddWidget(path, "Enemy Name Tags", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_REMOTE_CROWD_CONTROL("EnemyNameTags"))
        .RaceDisable(true)
        .Options(CheckboxOptions().Tooltip(
            "When viewers spawn enemies, the enemy will have a name tag above them with the viewer's name."));
    AddWidget(path, "Spawned Enemies Ignored Ingame", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_REMOTE_CROWD_CONTROL("SpawnedEnemiesIgnoredIngame"))
        .RaceDisable(true)
        .Options(CheckboxOptions().Tooltip("Enemies spawned by CrowdControl won't be considered for \"clear enemy "
                                           "rooms\", so they don't need to be killed to complete these rooms."));
    path.sidebarName = "HiveShock";
    AddSidebarEntry("Network", path.sidebarName, 3);
    path.column = SECTION_COLUMN_1;

    AddWidget(path, "About HiveShock", WIDGET_SEPARATOR_TEXT);
    AddWidget(path,
              "HiveShock is a lightweight TCP server built into this client: an external "
              "app/controller connects to it and sends JSON commands to spawn enemies or apply "
              "effects (heal, damage, buffs, teleports, etc.) on your live game.\n"
              "\n"
              "Unlike Sail/Crowd Control, HiveShock listens for an incoming connection instead "
              "of dialing out. It only accepts connections from this computer (127.0.0.1), so run "
              "the controller app on the same machine and point it at the address shown below "
              "once enabled.",
              WIDGET_TEXT);

    AddWidget(path, "Port", WIDGET_CUSTOM).CustomFunction([](WidgetInfo& info) {
        ImGui::BeginDisabled(HiveShock::Instance->IsEnabled() || CVarGetInteger(CVAR_SETTING("DisableChanges"), 0));
        ImGui::Text("%s", info.name.c_str());
        CVarInputInt("##PortHiveShock", CVAR_REMOTE_HIVESHOCK("Port"),
                     InputOptions()
                         .Color(THEME_COLOR)
                         .PlaceholderText("43000")
                         .DefaultValue("43000")
                         .Size(ImVec2(ImGui::GetFontSize() * 5, 0))
                         .LabelPosition(LabelPositions::None));
        ImGui::EndDisabled();
    });
    AddWidget(path, "Enable##HiveShock", WIDGET_BUTTON)
        .PreFunc([](WidgetInfo& info) {
            uint16_t port = CVarGetInteger(CVAR_REMOTE_HIVESHOCK("Port"), 43000);
            info.options->disabled = !(port > 1024 && port < 65535);
            if (HiveShock::Instance->IsEnabled()) {
                info.name = "Disable##HiveShock";
            } else {
                info.name = "Enable##HiveShock";
            }
        })
        .Callback([](WidgetInfo& info) {
            if (HiveShock::Instance->IsEnabled()) {
                CVarClear(CVAR_REMOTE_HIVESHOCK("Enabled"));
                Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
                HiveShock::Instance->Disable();
            } else {
                CVarSetInteger(CVAR_REMOTE_HIVESHOCK("Enabled"), 1);
                Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
                HiveShock::Instance->Enable();
            }
        });
    AddWidget(path, "Use Enemy Limits", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_REMOTE_HIVESHOCK("UseLimits"))
        .RaceDisable(false)
        .Options(CheckboxOptions().DefaultValue(true).Tooltip(
            "On: the limits below apply, and the enemies that do not fit wait in the queue.\n"
            "Off: the limits are ignored and every enemy enters right away, one after another. Many enemies together "
            "can lower the frame rate or make the game unstable, and some hits may not register. Only a safety cap of "
            "100 alive stays."));
    AddWidget(path, "Enemy Load Limit: %d", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_REMOTE_HIVESHOCK("MaxLoad"))
        .PreFunc(DisableWithoutHiveShockLimits)
        .Options(IntSliderOptions().Min(4).Max(100).DefaultValue(14).Format("%d").Tooltip(
            "How many enemies spawned through HiveShock can be alive at once. Each enemy uses "
            "1 to 4 points (bats and cuccos 1, Dark Link and Iron Knuckles 4). Extra spawns are "
            "never discarded: they wait in a queue and enter as enemies are defeated."));
    AddWidget(path, "HiveShock Status", WIDGET_TEXT).PreFunc([](WidgetInfo& info) {
        info.isHidden = !HiveShock::Instance->IsEnabled();
        if (HiveShock::Instance->HasClient()) {
            info.name = "Client connected";
        } else if (HiveShock::Instance->IsListening()) {
            info.name = "Listening on " + HiveShock::Instance->GetListenEndpoint();
        } else {
            info.name = "Starting...";
        }
    });
    AddWidget(path, "Elite Head Start: %d", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_REMOTE_HIVESHOCK("EliteReserve"))
        .PreFunc(DisableWithoutHiveShockLimits)
        .Options(IntSliderOptions().Min(0).Max(40).DefaultValue(10).Format("%d").Tooltip(
            "Points on top of the Enemy Load Limit that only elite enemies (Iron Knuckle, Dark "
            "Link, Stalfos...) can use, so the first ones enter at once without waiting for "
            "ordinary enemies to be defeated. It is not a ceiling: elites can also use the ordinary "
            "limit, and while an elite waits, the room that frees up as ordinary enemies are "
            "defeated is reserved for it (no new ordinary enemy enters) until it fits. 0 turns the "
            "head start off."));
    AddWidget(path, "Elite Enemies First", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_REMOTE_HIVESHOCK("ElitePriority"))
        .PreFunc(DisableWithoutHiveShockLimits)
        .RaceDisable(false)
        .Options(CheckboxOptions().DefaultValue(true).Tooltip(
            "Elite enemies (Iron Knuckle, Garo Master, Eyegore, Dark Link, Dinolfos, Lizalfos, Stalfos, Garo, "
            "Floormaster and White Wolfos) go ahead of the ordinary ones waiting in the queue. They still respect "
            "the limits below: an elite waits for room like any other, but nothing ordinary is let in before it."));
    AddWidget(path, "Hard Limits (advanced)", WIDGET_SEPARATOR_TEXT);
    AddWidget(path,
              "These two caps protect the game from running out of collision slots (the PC limit is about 150). "
              "Defaults (32 and 40) are safe. Raising them lets many more enemies be alive at once but can lower the "
              "frame rate or make the game unstable, so raise them gradually and only if you need to. The Enemy Load "
              "Limit above is still applied first.",
              WIDGET_TEXT);
    AddWidget(path, "Max HiveShock Enemies Alive: %d", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_REMOTE_HIVESHOCK("MaxAlive"))
        .PreFunc(DisableWithoutHiveShockLimits)
        .Options(IntSliderOptions().Min(8).Max(80).DefaultValue(32).Format("%d").Tooltip(
            "Most enemies spawned through HiveShock that can be alive at once, whatever their "
            "weight. Default 32. Higher values can hurt performance or stability."));
    AddWidget(path, "Max Enemies In The Scene: %d", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_REMOTE_HIVESHOCK("MaxSceneEnemies"))
        .PreFunc(DisableWithoutHiveShockLimits)
        .Options(IntSliderOptions().Min(16).Max(100).DefaultValue(40).Format("%d").Tooltip(
            "Most enemies allowed in the scene in total, counting the game's own. Default 40. "
            "Spawns wait while the scene is at this number. Higher values can hurt performance or "
            "stability."));
    AddWidget(path, "Defeat Alive Enemies When Link Dies", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_REMOTE_HIVESHOCK("DefeatOnDeath"))
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "When Link dies, the HiveShock enemies that are still alive are removed and counted as defeated, so you "
            "never get stuck with enemies you cannot kill. The spawns still waiting in the queue carry on as usual. "
            "When off, the living enemies follow Link back into the scene after he dies."));
    AddWidget(path, "Enemies Disappear On Zone Change", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_REMOTE_HIVESHOCK("DespawnOnZoneChange"))
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "When Link changes zone (a room inside a dungeon or a loading screen) the HiveShock enemies that are "
            "still alive are left behind and counted as defeated. The spawns still waiting in the queue carry on "
            "and enter in the new zone. When off (default), the living enemies follow Link to the new zone."));
    AddWidget(path, "Enemy Counter", WIDGET_TEXT).PreFunc([](WidgetInfo& info) {
        info.isHidden = !HiveShock::Instance->IsEnabled();
        const HiveShock::Stats stats = HiveShock::Instance->GetStats();
        info.name = "Spawned " + std::to_string(stats.spawned) + " / " + std::to_string(stats.total) + "  |  Alive " +
                    std::to_string(stats.alive) + "  |  Waiting " + std::to_string(stats.waiting) + "  |  Defeated " +
                    std::to_string(stats.defeated);
        if (stats.eliteBankMax > 0) {
            info.name += "  |  Elite head start " + std::to_string(stats.eliteBank) + "/" +
                         std::to_string(stats.eliteBankMax) + " (" + std::to_string(stats.eliteWaiting) + " waiting)";
        }
    });
    AddWidget(path, "Reset Counter", WIDGET_BUTTON)
        .Options(ButtonOptions().Tooltip("Starts counting from now. Enemies that are alive or waiting stay counted."))
        .PreFunc([](WidgetInfo& info) { info.isHidden = !HiveShock::Instance->IsEnabled(); })
        .Callback([](WidgetInfo& info) { HiveShock::Instance->ResetStats(); });
    AddWidget(path, "Toggle Enemy Counter Window", WIDGET_WINDOW_BUTTON)
        .CVar(CVAR_WINDOW("HiveShockCounter"))
        .RaceDisable(false)
        .WindowName("HiveShock Counter")
        .Options(WindowButtonOptions().Tooltip(
            "Shows a small on-screen counter of the enemies sent through HiveShock: spawned out of the total "
            "received, alive, waiting in the queue and defeated."));

    AddWidget(path, "Updates", WIDGET_SEPARATOR_TEXT);
    AddWidget(path, "Version", WIDGET_TEXT).PreFunc([](WidgetInfo& info) {
        // The first time this page is drawn in a session it looks for a new release (one request, off the game
        // thread). After that only the button below asks again.
        HiveShockUpdater::CheckOnce();
        const HiveShockUpdater::Snapshot update = HiveShockUpdater::GetSnapshot();
        info.name = "Version: " + (update.current.empty() ? std::string("development build") : update.current);
        if (!update.latest.empty()) {
            info.name += "  |  Latest release: " + update.latest;
        }
    });
    AddWidget(path, "Update Status", WIDGET_TEXT).PreFunc([](WidgetInfo& info) {
        const HiveShockUpdater::Snapshot update = HiveShockUpdater::GetSnapshot();
        info.name = update.message;
        if (update.state == HiveShockUpdater::State::Downloading && update.percent > 0) {
            info.name += " " + std::to_string(update.percent) + "%";
        }
        info.isHidden = update.message.empty();
    });
    AddWidget(path, "Check For Updates", WIDGET_BUTTON)
        .Options(ButtonOptions().Tooltip("Asks GitHub whether a newer HiveShock release exists."))
        .PreFunc([](WidgetInfo& info) {
            const HiveShockUpdater::State state = HiveShockUpdater::GetSnapshot().state;
            info.options->disabled =
                state == HiveShockUpdater::State::Checking || state == HiveShockUpdater::State::Downloading;
        })
        .Callback([](WidgetInfo& info) { HiveShockUpdater::CheckNow(); });
    AddWidget(path, "Download Update", WIDGET_BUTTON)
        .Options(ButtonOptions().Tooltip(
            "Downloads the newest release for this system from GitHub. On Windows the files are unpacked and can "
            "be installed with one more click; on other systems the file is saved in your Downloads folder."))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = HiveShockUpdater::GetSnapshot().state != HiveShockUpdater::State::Available;
        })
        .Callback([](WidgetInfo& info) { HiveShockUpdater::Download(); });
    AddWidget(path, "Install And Restart", WIDGET_BUTTON)
        .Options(ButtonOptions().Tooltip(
            "Closes the game, copies the new files over the current ones and opens the game again. Your saves and "
            "settings are not touched."))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = !HiveShockUpdater::CanInstall() ||
                            HiveShockUpdater::GetSnapshot().state != HiveShockUpdater::State::Ready;
        })
        .Callback([](WidgetInfo& info) { HiveShockUpdater::InstallAndRestart(); });
    AddWidget(path, "Open Download Folder", WIDGET_BUTTON)
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = HiveShockUpdater::CanInstall() ||
                            HiveShockUpdater::GetSnapshot().state != HiveShockUpdater::State::Ready;
        })
        .Callback([](WidgetInfo& info) {
            const std::string location = HiveShockUpdater::GetSnapshot().location;
            if (!location.empty()) {
                SDL_OpenURL(std::string("file://" + location).c_str());
            }
        });
    AddWidget(path, "Open Release Page", WIDGET_BUTTON)
        .PreFunc([](WidgetInfo& info) {
            const HiveShockUpdater::State state = HiveShockUpdater::GetSnapshot().state;
            info.isHidden = state != HiveShockUpdater::State::Available && state != HiveShockUpdater::State::Ready;
        })
        .Callback([](WidgetInfo& info) {
            const std::string url = HiveShockUpdater::GetSnapshot().releaseUrl;
            if (!url.empty()) {
                SDL_OpenURL(url.c_str());
            }
        });

    path.sidebarName = "Anchor";
    AddSidebarEntry("Network", path.sidebarName, 2);
}

} // namespace SohGui
