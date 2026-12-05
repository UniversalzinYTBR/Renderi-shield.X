# Integração com o Mojo Launcher
O ALORA agora é um mod Forge 1.12.2 (mesmo esquema do RenderXS): o jar leva `libalora_render.so` dentro e o carrega na JVM do jogo.
Basta colocar `alora-0.3.0.jar` (artefato `alora-jar` do GitHub Actions) na pasta `mods`. Não precisa registrar nada no seletor de renderizadores.
O jogo continua usando o renderizador do Mojo (GL4ES); o ALORA roda ao lado, e o log mostra o auto-teste de desempenho do aparelho.
