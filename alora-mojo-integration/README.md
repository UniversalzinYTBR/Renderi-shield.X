# Integração com o Mojo Launcher

Não consegui ler o código do MojoLauncher (sem rede ao gerar este zip), então a ligação final no seletor NÃO foi feita automaticamente.

1. Rode o workflow no GitHub e baixe os artefatos `alora-render-arm64-v8a` e `alora-render-armeabi-v7a`.
2. `./apply_to_mojo.sh MojoLauncher artifacts` copia as `.so` e `AloraRender.java` para o fork e imprime onde os renderizadores são registrados.
3. Adicione uma entrada "ALORA RENDER" no mesmo ponto onde estão os outros renderizadores (lista de nomes/valores + mapeamento para a lib/env de cada um), chamando `AloraRender.init(config)` antes de iniciar o jogo. Se retornar `false`, use o renderizador padrão (fallback).
4. Importante: o Minecraft 1.12.2 desenha via OpenGL (LWJGL). Um backend Vulkan completo precisa de uma camada de tradução GL→Vulkan; isso ainda não existe aqui (ver `docs/STATUS.md`).
