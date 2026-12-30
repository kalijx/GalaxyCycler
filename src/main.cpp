#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <spdlog/sinks/basic_file_sink.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <string>
#include <thread>
#include <vector>

using namespace std::literals;

namespace
{
	std::vector<std::string> g_galaxies;
	std::atomic_bool g_pending{ false };
	int g_lastIndex = -1;

	std::string Lower(std::string s)
	{
		std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		return s;
	}

	void FindTextures()
	{
		const std::filesystem::path dir{ "Data/textures/sky/galaxies" };
		std::error_code ec;
		for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
			if (Lower(entry.path().extension().string()) == ".dds") {
				g_galaxies.push_back("sky\\galaxies\\" + entry.path().filename().string());
			}
		}
		std::sort(g_galaxies.begin(), g_galaxies.end());
		SKSE::log::info("Found {} galaxy textures", g_galaxies.size());
	}

	// Runs on the game's main thread
	void Update()
	{
		g_pending = false;
		auto* sky = RE::Sky::GetSingleton();
		auto* calendar = RE::Calendar::GetSingleton();
		if (!sky || !calendar || !sky->stars || !sky->stars->root) {
			return;
		}

		// The number changes at noon, so the swap is never visible
		const int night = static_cast<int>(std::floor(calendar->GetDaysPassed() - 0.5f));
		const int count = static_cast<int>(g_galaxies.size());
		const int index = ((night % count) + count) % count;
		const auto& path = g_galaxies[index];
		const auto wanted = Lower(path);

		RE::BSVisit::TraverseScenegraphGeometries(sky->stars->root.get(), [&](RE::BSGeometry* geometry) {
			auto& effect = geometry->GetGeometryRuntimeData().properties[RE::BSGeometry::States::kEffect];
			auto* prop = skyrim_cast<RE::BSSkyShaderProperty*>(effect.get());
			if (!prop || !prop->pBaseTexture) {
				return RE::BSVisit::BSVisitControl::kContinue;
			}

			const auto current = Lower(prop->pBaseTexture->name.c_str());
			// Only the galaxy layer: skip stars and constellations
			if (current.find("galax") == std::string::npos || current.ends_with(wanted)) {
				return RE::BSVisit::BSVisitControl::kContinue;
			}

			auto* textures = RE::BSShaderTextureSet::Create();
			textures->SetTexturePath(RE::BSTextureSet::Texture::kDiffuse, path.c_str());
			RE::NiPointer<RE::NiSourceTexture> texture;
			textures->SetTexture(RE::BSTextureSet::Texture::kDiffuse, texture);
			if (texture) {
				prop->pBaseTexture = texture.get();
				if (g_lastIndex != index) {
					g_lastIndex = index;
					SKSE::log::info("Night {}: {}", night, path);
				}
			}
			return RE::BSVisit::BSVisitControl::kContinue;
		});
	}

	void OnMessage(SKSE::MessagingInterface::Message* message)
	{
		if (message->type != SKSE::MessagingInterface::kDataLoaded) {
			return;
		}
		FindTextures();
		if (g_galaxies.empty()) {
			return;
		}
		std::thread([] {
			while (true) {
				std::this_thread::sleep_for(2s);
				if (!g_pending.exchange(true)) {
					SKSE::GetTaskInterface()->AddTask(Update);
				}
			}
		}).detach();
	}

	void SetupLog()
	{
		auto dir = SKSE::log::log_directory();
		if (!dir) {
			return;
		}
		auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>((*dir / "GalaxyCycler.log").string(), true);
		auto logger = std::make_shared<spdlog::logger>("log", std::move(sink));
		logger->flush_on(spdlog::level::info);
		spdlog::set_default_logger(std::move(logger));
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* skse)
{
	SKSE::Init(skse);
	SetupLog();
	SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
	return true;
}
