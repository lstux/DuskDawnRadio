# Correctif d'ESP32-audioI2S 4.0.1 appliqué avant la compilation (idempotent).
#
# Certains serveurs (épisodes .m4a de Radio France) annoncent « Accept-Ranges: bytes » mais
# ignorent ensuite l'en-tête Range et renvoient le fichier entier (200 au lieu de 206).
# La librairie croit alors avoir sauté au bon endroit, l'analyse de l'en-tête M4A boucle et
# l'épisode ne démarre jamais. Ici, si la réponse n'a pas de Content-Range, on lit et jette
# les octets jusqu'à la position voulue.
import glob
import os

MARK = "DuskDawnRadio patch"

PATCHES = [
    ('#include "Audio.h"\n',
     '#include "Audio.h"\nstatic bool s_ddrContentRange = false; // DuskDawnRadio patch : réponse 206 reçue\n'),
    ('        info(*this, Audio::evt_info, "{}: {}", name, value);\n        m_f_acceptRanges = true;\n',
     '        info(*this, Audio::evt_info, "{}: {}", name, value);\n        s_ddrContentRange = true;\n        m_f_acceptRanges = true;\n'),
    ('            r = httpRange(position, len);\n',
     '            s_ddrContentRange = false;\n            r = httpRange(position, len);\n'),
    ('''            m_audioFilePosition = position;
            m_rangeEndPos = position + m_audioFileSize; // content-length of this range
''', '''            if (!s_ddrContentRange && position > 0) {
                // DuskDawnRadio : Range ignoré par le serveur (fichier entier), on saute les octets.
                AUDIO_LOG_WARN("server ignored range request, skipping {} bytes", position);
                uint8_t  skipbuf[1024];
                uint32_t left = position, t0 = millis(), chunk = 0;
                while (left && millis() - t0 < 15000) {
                    int n = m_client->available() ? m_client->read(skipbuf, left < sizeof(skipbuf) ? left : sizeof(skipbuf)) : 0;
                    if (n > 0) {
                        left -= n;
                        t0 = millis();
                        if ((chunk += n) >= 32768) { chunk = 0; vTaskDelay(1); }
                    } else if (!m_client->connected()) {
                        break;
                    } else {
                        vTaskDelay(1);
                    }
                }
                if (left) {
                    AUDIO_LOG_ERROR("skipping failed, {} bytes left", left);
                    return 0;
                }
                if (m_audioFileSize >= position) m_audioFileSize -= position;
            }
            m_audioFilePosition = position;
            m_rangeEndPos = position + m_audioFileSize; // content-length of this range
'''),
]


def patch(path):
    src = open(path, encoding="utf-8").read()
    if MARK in src:
        return
    for old, new in PATCHES:
        if src.count(old) != 1:
            raise SystemExit("patch_audio.py : motif introuvable ou multiple dans %s :\n%s" % (path, old))
        src = src.replace(old, new)
    open(path, "w", encoding="utf-8").write(src)
    print("patch_audio.py : %s corrigé" % path)


def find_files(dirs):
    out = []
    for d in dirs:
        out += glob.glob(os.path.join(d, "*", "src", "Audio.cpp"))
    return [f for f in out if os.path.exists(os.path.join(os.path.dirname(f), "aac_decoder"))]


if __name__ == "SCons.Script":
    Import("env")  # noqa: F821
    dirs = [os.path.join(env.subst("$PROJECT_LIBDEPS_DIR"), env.subst("$PIOENV"))]  # noqa: F821
    extra = env.GetProjectOption("lib_extra_dirs", [])  # noqa: F821
    if isinstance(extra, str):
        extra = [x.strip() for x in extra.replace(",", "\n").splitlines() if x.strip()]
    dirs += [env.subst(d) for d in extra]  # noqa: F821
    files = find_files(dirs)
    if not files:
        raise SystemExit("patch_audio.py : ESP32-audioI2S introuvable dans " + ", ".join(dirs))
    for f in files:
        patch(f)
