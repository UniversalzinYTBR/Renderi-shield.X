# Relatório — ALORA 0.1.0 (versão mantida em 0.1.0 para publicar depois)

## Realmente executado neste ambiente (PC Linux, sem NDK, sem GPU, sem Minecraft)
| Item | Resultado |
|---|---|
| Testes C++ (otimizador, LOD, animação, batching, cache, config, chunks, compressão, SMD) | passaram |
| Benchmark do núcleo (PC, 1 thread) | rodou (ver saída do CI) |
| Java compilado contra STUBS das classes do Minecraft/Forge com `-source 8 -target 8` | compilou; bytecode major 52 |
| `scripts/verify_jar.py` testado com jar sintético (classes reais + .so falsos) | aceita jar correto; recusa ELF de ABI errada e bytecode 65 |
| Sintaxe da sonda Vulkan e da ponte JNI contra cabeçalhos FALSOS (stubs) | ok |
| YAML do workflow | válido |

## NÃO executado (o GitHub Actions ou o aparelho é que vão provar)
- Compilação com Android NDK (armeabi-v7a, arm64-v8a) e dependências das `.so`.
- `./gradlew build` (ForgeGradle) e o jar final. Java contra a API REAL do Forge/Minecraft (usei stubs escritos de memória).
- Carregamento JNI, menu, HUD de FPS e a sonda Vulkan dentro do jogo/aparelho.

## Vulkan — o que existe e o que não existe
- Existe: sonda em tempo de execução (`dlopen libvulkan.so`) que cria instância e dispositivo lógico de teste e relata no log/menu.
- NÃO existe: backend de desenho Vulkan (pipeline, swapchain, apresentação). Motivos: o Minecraft 1.12.2 desenha em OpenGL (LWJGL) numa superfície EGL que pertence ao Mojo/GL4ES; um mod Forge não consegue trocar isso, e apresentar Vulkan exigiria mudar o launcher. Sem Vulkan SDK/GPU/glslang aqui, não dá para escrever e validar pipeline.
- A seleção "Auto" sempre usa OpenGL; escolher "Vulkan" mostra aviso e continua em OpenGL. Nada é simulado.
- Se o J6 (Mali-T830) tem Vulkan real, o log vai dizer ("Vulkan: ..." na linha ALORA).

## Mojo Launcher
Sem entrada no seletor de renderizadores (não implementada, não testada). O ALORA roda como mod Forge ao lado do renderizador do Mojo.

## Ainda não implementado
Desenho Vulkan; ligação do menu LOD/qualidade/otimização a um renderizador real (hoje só vão para o núcleo/teste); instancing e culling de entidades no jogo; ganho de FPS medido; Pixelmon real (parser SMD não validado com arquivos reais); OptiFine.
