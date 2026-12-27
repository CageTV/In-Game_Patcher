#include "logger.h"
#include "Events.h"
#include "Manager.h"
#include "Hooks.h"
#include "MCP.h"
#include "Utils.h"
#include "Translations.h"
#include "BOS.h"

void OnMessage(SKSE::MessagingInterface::Message* message) {
    if (message->type == SKSE::MessagingInterface::kDataLoaded) {

        //This will create new files only if missing
        const auto& bosFolder = Utils::BosFolder();
        const std::string bosFile = bosFolder + "InGamePatcher_SWAP.ini";
        std::error_code ec;
        std::filesystem::create_directories(bosFolder, ec);
        // Coming from an older Base Object Swapper: carry the existing patches over to the new folder.
        const std::string oldBosFile = "Data\\InGamePatcher_SWAP.ini";
        if (bosFile != oldBosFile && !std::filesystem::exists(bosFile, ec) && std::filesystem::exists(oldBosFile, ec)) {
            if (std::filesystem::copy_file(oldBosFile, bosFile, ec)) {
                logger::info("Copied {} to {}", oldBosFile, bosFile);
            } else {
                logger::error("Could not copy {} to {}: {}", oldBosFile, bosFile, ec.message());
            }
        }
        Utils::CreateNewBOSFile(bosFile);
        BOSIniManager::GetSingleton()->SetFile(bosFile);
        Utils::CreateNewKIDFile("Data\\InGamePatcher_KID.ini");

        const auto lang = Translations::GetValidLanguage();
        Translations::LoadTranslations(lang);
        if (REX::W32::GetModuleHandle(L"ObjectManipulationOverhaul")) {
            OMO_installed = true;
            Utils::LoadKeyConfig("Data\\Object Manipulation Overhaul\\KeyConfiguration.txt");
        } else {
            logger::info("Object Manipulation Overhaul is not installed");
        }
        Hooks::Install();
        EventSinks::Install();
        MCP::Register();
        auto PatcherPrompt = PatcherPromptSink::GetSingleton();
        PatcherPrompt->RegisterSkyPrompt(lang);
        PatcherPrompt->InitPrompts();
    }
    if (message->type == SKSE::MessagingInterface::kNewGame || message->type == SKSE::MessagingInterface::kPostLoadGame) {
        // Post-load
    }
}

SKSEPluginLoad(const SKSE::LoadInterface *skse) {

    SetupLog();
    logger::info("Plugin loaded");
    SKSE::Init(skse);
    Version = skse->RuntimeVersion();
    logger::info("Game version: {}", Version.string());
    SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
    return true;
}
