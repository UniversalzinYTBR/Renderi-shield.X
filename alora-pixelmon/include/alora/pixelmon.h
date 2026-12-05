// ALORA PIXELMON — carregador SMD (Studiomdl ASCII) -> Model/Skeleton/Clip, e pipeline otimizado (malha + LODs).
// ATENCAO: o formato dos arquivos da sua versao do Pixelmon NAO foi verificado contra arquivos reais.
#pragma once
#include <memory>
#include <string>

#include "alora/animation.h"
#include "alora/lod.h"

namespace alora {

struct SmdOptions { float scale = 1.f; bool flipWinding = false; };
struct SmdResult {
  bool ok = false;
  std::string error;
  Skeleton skeleton;
  std::vector<std::string> boneNames, materials;
  Model model;  // uma Mesh por material
  Clip clip;    // frames do bloco 'skeleton'
};
SmdResult parseSmd(const std::string& text, const SmdOptions& opt = {});
// Anima um esqueleto já conhecido com um SMD só de animação.
bool parseSmdAnimation(const std::string& text, const Skeleton& sk, Clip& out, float fps = 30.f, std::string* err = nullptr);

struct PixelmonAsset {
  std::string name;
  std::vector<std::string> materials;
  Skeleton skeleton;
  Model base;     // otimizado, qualidade original
  LodModel lods;
  size_t bytes() const;
};
std::shared_ptr<PixelmonAsset> buildPixelmonAsset(const std::string& name, const std::string& smdText, const LodConfig& lod,
                                                  const SmdOptions& opt, std::string* err);
// Chave de pose para instancing: mesma animação e mesmo instante quantizado => compartilham instância.
uint32_t poseKey(uint32_t clipId, float time, float quantumSeconds = 1.f / 30.f);
}  // namespace alora
