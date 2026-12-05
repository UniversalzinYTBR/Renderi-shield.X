# ALORA 0.1.0 — mod Forge 1.12.2 + núcleo C++ (menu, HUD de FPS, motor de modelos e chunks)

## Instalar (Mojo Launcher)
1. GitHub: rode **Actions → Build ALORA**. Baixe o artefato **alora-jar** (e `log-native-*` se algo falhar).
2. Coloque `alora-0.1.0.jar` em `.../instances/<sua instância 1.12.2 Forge>/mods/` (junto com o RenderXS).
3. Abra o jogo: botão **ALORA** no canto superior esquerdo (menu principal, pausa e Opções) abre o menu. HUD de FPS à direita.
4. Config salva em `config/alora.cfg`. Opções JVM: `-Dalora.vulkan=false` (não sondar Vulkan), `-Dalora.selftest=false`.

## Build
`bash scripts/build-native.sh linux64` (testes C++) · `./gradlew build` (jar; precisa JDK 8 e as `.so` em `src/main/resources/natives/<abi>/`).
Veja `docs/RELATORIO.md` (o que foi testado de verdade) e `docs/STATUS.md`.
