#!/usr/bin/env python3
"""Verifica o jar final: classes, mcmod.info, bytecode Java 8 (versão 52) e bibliotecas .so por ABI."""
import json, struct, sys, zipfile

REQUIRED_CLASSES = [
    "com/alora/AloraMod.class", "com/alora/AloraState.class", "com/alora/Reference.class",
    "com/alora/jni/NativeLoader.class", "com/alora/render/AloraRender.class",
    "com/alora/config/AloraConfig.class", "com/alora/client/FpsHud.class",
    "com/alora/client/GuiAloraConfig.class", "com/alora/client/AloraGuiHandler.class",
    "com/alora/client/AloraSlider.class",
]
# ABI -> (EI_CLASS, e_machine)
ABIS = {"armeabi-v7a": (1, 40), "arm64-v8a": (2, 183)}
MIN_SO_BYTES = 20 * 1024  # placeholders vazios de 1 byte devem falhar


def main(path):
    errors = []
    z = zipfile.ZipFile(path)
    names = set(z.namelist())
    for c in REQUIRED_CLASSES:
        if c not in names:
            errors.append("classe ausente: " + c)
    classes = [n for n in names if n.endswith(".class")]
    bad = []
    for n in classes:
        d = z.read(n)
        if d[:4] != b"\xca\xfe\xba\xbe":
            bad.append(n + " (magic inválido)")
        else:
            major = struct.unpack(">H", d[6:8])[0]
            if major != 52:
                bad.append("%s (bytecode %d, esperado 52 = Java 8)" % (n, major))
    errors += ["bytecode: " + b for b in bad]
    if "mcmod.info" not in names:
        errors.append("mcmod.info ausente")
    else:
        text = z.read("mcmod.info").decode("utf-8")
        if "${" in text:
            errors.append("mcmod.info com variável não expandida")
        try:
            info = json.loads(text)
            if info[0].get("modid") != "alora":
                errors.append("mcmod.info: modid diferente de alora")
        except Exception as e:  # noqa
            errors.append("mcmod.info inválido: %s" % e)
    for abi, (ei_class, machine) in ABIS.items():
        so = "natives/%s/libalora_render.so" % abi
        if so not in names:
            errors.append("biblioteca ausente: " + so)
            continue
        d = z.read(so)
        if len(d) < MIN_SO_BYTES or d[:4] != b"\x7fELF":
            errors.append("%s não é um ELF válido (%d bytes)" % (so, len(d)))
            continue
        got_class, got_machine = d[4], struct.unpack("<H", d[18:20])[0]
        if (got_class, got_machine) != (ei_class, machine):
            errors.append("%s: ELF classe=%d máquina=%d, esperado classe=%d máquina=%d" % (so, got_class, got_machine, ei_class, machine))
    print("classes: %d | entradas no jar: %d" % (len(classes), len(names)))
    if errors:
        print("\n".join("FALHA: " + e for e in errors))
        return 1
    print("jar OK: classes, mcmod.info, bytecode 52 e .so (armeabi-v7a, arm64-v8a)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
