# Status real do ALORA RENDER 0.2

## Implementado e testado (testes no host: `ctest`)
- **Modelos:** otimizador de malha (dedupe, degenerados, cache Forsyth), LOD por clusterização com transição suave,
  compressão de vértices (56 -> 20 bytes, erro medido nos testes), animação esquelética + skinning CPU (NEON em ARM),
  animação reduzida por distância, cache LRU assíncrono, batching/instancing com chave de pose.
- **Chunks (alora-chunk):** mesher com culling de faces (inclusive entre chunks), oclusão ambiente por vértice,
  passe opaco/transparente separados, ChunkManager assíncrono priorizado por distância, remesh de vizinhos ao editar,
  copy-on-write de blocos, descarte por distância, orçamento de memória (reduz distância efetiva), frustum culling e ordenação.
  Medido no PC (1 thread): 197 chunks (dist 8) gerados+meshados em ~435 ms.
- **Pixelmon (alora-pixelmon):** parser SMD (nós, esqueleto, triângulos, pesos, animação) -> Model/Skeleton/Clip,
  pipeline otimiza + gera LODs. NÃO verifiquei se o seu Pixelmon usa SMD/o mesmo eixo (Z-up) dos arquivos reais.

## Escrito, compilado só no CI (não testei aqui)
- Detecção Vulkan (baseline 1.0) + fallback; ponte JNI (init, caps, selfTest, loadSmd); classe Java.

## NÃO implementado
- Pipeline Vulkan de desenho (swapchain, framebuffers, sombras, água, céu, partículas) e tradução GL->Vulkan do 1.12.2.
- Registro no seletor do Mojo (manual, ver alora-mojo-integration), mod Forge, hooks reais no Pixelmon.
- Leitor de .pqc/.bmd do Pixelmon, occlusion culling, GPU skinning, Vulkan Compute, painel em jogo.
- Nenhum ganho de FPS foi medido em aparelho/Pixelmon.

## 0.3 — mudança de arquitetura
- Agora é um mod Forge (ForgeGradle 3, Gradle 5.6.4, JDK 8) com a .so embutida e carregada na JVM, como o RenderXS.
- Vulkan fica desligado por padrão (`-DALORA_ENABLE_VULKAN=ON` para ligar): o jogo roda em GL4ES/OpenGL ES.
- O mod ainda NÃO desenha nem substitui nada do Minecraft: carrega o núcleo e loga um auto-teste (modelos e chunks) no aparelho.
