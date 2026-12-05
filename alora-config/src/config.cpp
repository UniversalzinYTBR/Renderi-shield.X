#include "alora/config.h"

#include <algorithm>
#include <sstream>

namespace alora {
namespace {
std::string trim(const std::string& s) {
  size_t b = s.find_first_not_of(" \t\r\n"), e = s.find_last_not_of(" \t\r\n");
  return b == std::string::npos ? "" : s.substr(b, e - b + 1);
}
bool toBool(const std::string& v, bool def) {
  if (v == "1" || v == "true" || v == "on") return true;
  if (v == "0" || v == "false" || v == "off") return false;
  return def;
}
int toInt(const std::string& v, int def) { try { return std::stoi(v); } catch (...) { return def; } }
float toFloat(const std::string& v, float def) { try { return std::stof(v); } catch (...) { return def; } }
}  // namespace

void Config::clamp() {
  modelQuality = std::clamp(modelQuality, 0, 3);
  lodBias = std::clamp(lodBias, 0.25f, 4.0f);
  animQuality = std::clamp(animQuality, 0, 3);
  entityDistance = std::clamp(entityDistance, 8.0f, 256.0f);
  textureQuality = std::clamp(textureQuality, 0, 3);
  lighting = std::clamp(lighting, 0, 3);
  particles = std::clamp(particles, 0, 2);
  water = std::clamp(water, 0, 2);
  renderDistance = std::clamp(renderDistance, 2, 32);
  threads = std::clamp(threads, 0, 16);
  modelCacheMB = std::clamp(modelCacheMB, 16, 1024);
  fpsLimit = std::clamp(fpsLimit, 0, 240);
}

Config Config::parse(const std::string& text) {
  Config c;
  std::istringstream in(text);
  std::string line;
  while (std::getline(in, line)) {
    line = trim(line);
    if (line.empty() || line[0] == '#') continue;
    size_t eq = line.find('=');
    if (eq == std::string::npos) continue;
    std::string k = trim(line.substr(0, eq)), v = trim(line.substr(eq + 1));
    if (k == "modelQuality") c.modelQuality = toInt(v, c.modelQuality);
    else if (k == "pokemonLod") c.pokemonLod = toBool(v, c.pokemonLod);
    else if (k == "lodBias") c.lodBias = toFloat(v, c.lodBias);
    else if (k == "animQuality") c.animQuality = toInt(v, c.animQuality);
    else if (k == "entityDistance") c.entityDistance = toFloat(v, c.entityDistance);
    else if (k == "textureQuality") c.textureQuality = toInt(v, c.textureQuality);
    else if (k == "lighting") c.lighting = toInt(v, c.lighting);
    else if (k == "shadows") c.shadows = toBool(v, c.shadows);
    else if (k == "particles") c.particles = toInt(v, c.particles);
    else if (k == "water") c.water = toInt(v, c.water);
    else if (k == "renderDistance") c.renderDistance = toInt(v, c.renderDistance);
    else if (k == "threads") c.threads = toInt(v, c.threads);
    else if (k == "gpuCompute") c.gpuCompute = toBool(v, c.gpuCompute);
    else if (k == "modelCacheMB") c.modelCacheMB = toInt(v, c.modelCacheMB);
    else if (k == "fpsLimit") c.fpsLimit = toInt(v, c.fpsLimit);
    else if (k == "vulkanProbe") c.vulkanProbe = toBool(v, c.vulkanProbe);
  }
  c.clamp();
  return c;
}

std::string Config::serialize() const {
  std::ostringstream o;
  o << "modelQuality=" << modelQuality << "\npokemonLod=" << pokemonLod << "\nlodBias=" << lodBias
    << "\nanimQuality=" << animQuality << "\nentityDistance=" << entityDistance
    << "\ntextureQuality=" << textureQuality << "\nlighting=" << lighting << "\nshadows=" << shadows
    << "\nparticles=" << particles << "\nwater=" << water << "\nrenderDistance=" << renderDistance
    << "\nthreads=" << threads << "\ngpuCompute=" << gpuCompute << "\nmodelCacheMB=" << modelCacheMB
    << "\nfpsLimit=" << fpsLimit << "\nvulkanProbe=" << vulkanProbe << "\n";
  return o.str();
}

Config Config::preset(const std::string& name) {
  Config c;
  if (name == "low") {
    c.modelQuality = 1; c.lodBias = 0.6f; c.animQuality = 1; c.entityDistance = 32; c.textureQuality = 1;
    c.lighting = 1; c.shadows = false; c.particles = 0; c.water = 0; c.renderDistance = 4; c.modelCacheMB = 64;
  } else if (name == "high") {
    c.modelQuality = 3; c.lodBias = 1.5f; c.animQuality = 3; c.entityDistance = 96; c.textureQuality = 3;
    c.lighting = 3; c.shadows = true; c.particles = 2; c.water = 2; c.renderDistance = 12; c.modelCacheMB = 256;
  }
  c.clamp();
  return c;
}

}  // namespace alora
