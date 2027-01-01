// Ecrit le fichier son.xml d'une voiture a partir d'un moteur de la bibliotheque firing-order.
// Ne pas lancer a la main : voir outils/son-voiture.sh
#define FIRING_ORDER_NO_APP
#if defined(__SSE2__)
#include <xmmintrin.h>
#endif
#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
namespace fo {
#include "firing-order/firing-order.cpp"
#include "EngineFile.h"
}

static std::string xml(const std::string &s)
{
    std::string r;
    for (char c : s)
        r += c == '&' ? "&amp;" : c == '<' ? "&lt;" : c == '"' ? "&quot;" : std::string(1, c);
    return r;
}

int main(int argc, char **argv)
{
    const std::vector<fo::EngineSpec> engines = fo::makeEngines();

    for (const fo::EngineSpec &s : engines)
    {
        if (argc < 2)
        {
            printf("%-24s %s\n", s.name.c_str(), s.blurb.c_str());
            continue;
        }
        if (s.name != argv[1])
            continue;

        printf("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
               "<!-- Son de cette voiture, et d'elle seule. Point de depart : \"%s\" (firing-order, licence MIT).\n"
               "     Chaque reglage est explique dans contenu/README.md ou firing-order.cpp, \"struct EngineSpec\". -->\n"
               "<!DOCTYPE params SYSTEM \"../../../params.dtd\">\n"
               "<params name=\"Sound\" type=\"template\">\n\t<section name=\"Engine Sound\">\n", xml(s.name).c_str());
        printf("\t\t<attstr name=\"name\" val=\"%s\"/>\n", xml(argc > 2 ? argv[2] : s.name).c_str());
        printf("\t\t<attstr name=\"kind\" in=\"four-stroke,two-stroke,rotary\" val=\"%s\"/>\n", fo::KindNames[(int)s.kind]);
        printf("\t\t<attstr name=\"blown\" in=\"none,turbo,roots\" val=\"%s\"/>\n", fo::BlownNames[(int)s.blown]);
        printf("\t\t<attstr name=\"bov\" in=\"none,blow-off,flutter\" val=\"%s\"/>\n", fo::ValveNames[(int)s.bov]);
#define SWITCH(f) printf("\t\t<attstr name=\"" #f "\" in=\"yes,no\" val=\"%s\"/>\n", s.f ? "yes" : "no");
        ENGINE_SWITCHES(SWITCH)
#define NUMBER(f) printf("\t\t<attnum name=\"" #f "\" val=\"%.6g\"/>\n", s.f);
        ENGINE_NUMBERS(NUMBER)
        printf("\t\t<attnum name=\"crossAfter\" val=\"%d\"/>\n\t\t<attnum name=\"gears\" val=\"%d\"/>\n"
               "\t\t<attnum name=\"propBlades\" val=\"%d\"/>\n", s.crossAfter, s.gears, s.propBlades);
        for (int i = 0; i < 3; i++)
            printf("\t\t<attnum name=\"block %d\" val=\"%.6g\"/>\n", i + 1, s.block[i]);
        printf("\t\t<section name=\"Cylinders\">\n");
        for (size_t i = 0; i < s.cyl.size(); i++)
            printf("\t\t\t<section name=\"%zu\">\n\t\t\t\t<attnum name=\"fireDeg\" val=\"%.6g\"/>\n"
                   "\t\t\t\t<attnum name=\"bank\" val=\"%d\"/>\n\t\t\t\t<attnum name=\"headerLen\" val=\"%.6g\"/>\n"
                   "\t\t\t\t<attnum name=\"header\" val=\"%d\"/>\n\t\t\t</section>\n",
                   i + 1, s.cyl[i].fireDeg, s.cyl[i].bank, s.cyl[i].headerLen, s.cyl[i].header);
        printf("\t\t</section>\n\t\t<section name=\"Exhaust\">\n");
        for (size_t i = 0; i < s.exhaust.size(); i++)
            printf("\t\t\t<section name=\"%zu\">\n\t\t\t\t<attnum name=\"len\" val=\"%.6g\"/>\n"
                   "\t\t\t\t<attnum name=\"dia\" val=\"%.6g\"/>\n\t\t\t\t<attnum name=\"lossHz\" val=\"%.6g\"/>\n"
                   "\t\t\t\t<attnum name=\"gain\" val=\"%.6g\"/>\n\t\t\t</section>\n",
                   i + 1, s.exhaust[i].len, s.exhaust[i].dia, s.exhaust[i].lossHz, s.exhaust[i].gain);
        printf("\t\t</section>\n\t</section>\n\n"
               "\t<!-- Petarades et flammes : street (catalyseurs, presque rien), sport ou race. -->\n"
               "\t<section name=\"Afterfire\">\n\t\t<attstr name=\"kind\" in=\"street,sport,race\" val=\"sport\"/>\n\t</section>\n\n"
               "\t<!-- Silencieux : street (feutre), sport, race (presque libre), none (aucun). Clapets : ouverts au-dessus de ce\n"
               "\t     regime et de cet accelerateur. \"engine place\" : front, middle ou rear ; sans lui, devine par le poids.\n"
               "\t     Sans cette section, l'echappement reste libre.\n"
               "\t<section name=\"Muffler\">\n\t\t<attstr name=\"kind\" in=\"street,sport,race,none\" val=\"sport\"/>\n"
               "\t\t<attstr name=\"valves\" in=\"yes,no\" val=\"yes\"/>\n\t\t<attnum name=\"valves open\" unit=\"rpm\" val=\"4000\"/>\n"
               "\t\t<attnum name=\"valves throttle\" unit=\"%%\" val=\"60\"/>\n\t</section> -->\n\n"
               "\t<!-- Fichiers .wav de cette voiture, dans son dossier. Sans eux, les sons communs du jeu.\n"
               "\t<section name=\"Samples\">\n\t\t<attstr name=\"backfire\" val=\"petarade.wav\"/>\n"
               "\t\t<attnum name=\"backfire volume\" val=\"1.0\"/>\n\t\t<attstr name=\"gear change\" val=\"rapport.wav\"/>\n"
               "\t\t<attnum name=\"gear change volume\" val=\"1.0\"/>\n\t</section> -->\n</params>\n");
        return 0;
    }
    if (argc < 2)
        return 0;
    fprintf(stderr, "Moteur inconnu : %s. Sans argument, la liste s'affiche.\n", argv[1]);
    return 1;
}
