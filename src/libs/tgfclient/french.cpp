/***************************************************************************

    file      : french.cpp
    copyright : (C) 2026 OpenSimRacing
    license   : GNU General Public License, version 2 or later

 ***************************************************************************/

// French for the texts which the data files only have in English.

#include <cstring>
#include <map>
#include <string>

#include "french.h"

static const char *const Texts[][2] =
{
    // Race messages
    { "Set", "À vos marques" },
    { "%s has abandoned the race", "%s abandonne la course" },
    { "penalty cleared", "pénalité effectuée" },
    { "Lap time cancelled: wall hit", "Tour annulé : mur touché" },
    { "Track limits: %.0f s of penalty", "Sortie de piste : %.0f s de pénalité" },
    { "Penalty %.0f s: throttle limited to 20 %%", "Pénalité %.0f s : gaz limités à 20 %%" },
    { "Penalty over, full throttle is back", "Pénalité terminée, plein gaz possible" },
    { "Penalty reduced, you slowed down", "Pénalité réduite, tu as ralenti" },

    // Display
    { "laps", "tours" },
    { "Laps", "Tours" },
    { "Laps:", "Tours :" },
    { "LAPS", "TOURS" },
    { "LAP", "TOUR" },
    { "BEST", "MEILLEUR" },
    { "BEST:", "MEILL. :" },
    { "LAST", "DERNIER" },
    { "LAST:", "DERN. :" },
    { "Delta best:", "Écart au meilleur :" },
    { "waiting valid lap", "pas encore de tour valable" },
    { "Compounds", "Gommes" },
    { "Next pit type", "Prochain arrêt" },
    { "F/R Brake Rep.", "Répart. freins av/ar" },
    { "Front ARB", "Antiroulis avant" },
    { "Rear ARB", "Antiroulis arrière" },
    { "F Pow Max Slip", "Diff. av. accél." },
    { "F Coa Max Slip", "Diff. av. décél." },
    { "R Pow Max Slip", "Diff. ar. accél." },
    { "R Coa Max Slip", "Diff. ar. décél." },
    { "C Pow Max Slip", "Diff. central accél." },
    { "C Coa Max Slip", "Diff. central décél." },
    { "Fuel", "Essence" },
    { "Repair", "Réparation" },
    { "New tires", "Pneus neufs" },
    { "Front wing", "Aileron avant" },
    { "Rear wing", "Aileron arrière" },
    { "Tyre compound", "Gomme" },
    { "Speed", "Vitesse" },
    { "Next view", "Vue suivante" },
    { "ForceFeedback", "Retour de force" },
    { "Inputs", "Commandes" },
    { "Time", "Temps" },

    // Race screens
    { "Game Paused", "Pause" },
    { "Player:", "Joueur :" },
    { "Select player to configure", "Choisir le joueur à régler" },
    { "Tyres compound:", "Gomme des pneus :" },
    { "Select tyre compounds", "Choisir la gomme des pneus" },
    { "Fuel:", "Essence :" },
    { "Add some fuel to the tank", "Ajouter de l'essence" },
    { "Drain the fuel tank to its minimum", "Vider le réservoir au minimum" },
    { "Fill the fuel tank completely", "Faire le plein" },
    { "Close and start the race", "Fermer et démarrer la course" },
    { "Accept and save changes", "Valider les changements" },
    { "Results", "Résultats" },
    { "Race is being simulated at maximum speed, please stand by.", "La course est calculée à pleine vitesse, un instant." },
    { "Restart the current race", "Recommencer la course" },
    { "Abort the current race", "Abandonner la course" },
    { "Return to the race", "Revenir à la course" },
    { "Adjust the Player's Controls", "Régler les commandes" },
    { "Adjust the Force Feedback configuration for the current car", "Régler le retour de force de cette voiture" },
    { "Skip the current session", "Passer à la séance suivante" },
    { "Quit the game", "Quitter le jeu" },
    { "Race stopped", "Course arrêtée" },

    // Loading screen
    { "Change cameras with keys F2-F11.", "Les touches F2 à F11 changent de caméra." },
    { "Configure display and graphic settings to your preferences for best results.", "Règle l'affichage à ton goût dans le launcher." },
    { "Toggle mirror camera with key 9 (interior view only).", "La touche 9 affiche ou cache le rétroviseur (vue intérieure)." },
    { "Setup your car for maximum performance in Garage->Setup.", "Règle ta voiture pour en tirer le meilleur." },
    { "Several robot types are available to choose from, with different behaviours.", "Les adversaires ne conduisent pas tous de la même façon." },
    { "The dashboard allows changing in-race settings, such as tyre compounds.", "Le tableau de bord change des réglages en course, comme la gomme des pneus." },
    { "In Osggraph, customize HUD elements by pressing Ctrl+8.", "Ctrl+8 permet de déplacer les éléments affichés en course." },

    // Keys
    { "Select Next Car", "Voiture suivante" },
    { "Select Previous Car", "Voiture précédente" },
    { "Perform Action", "Valider" },
    { "Toggle Fullscreen", "Plein écran" },
    { "Help", "Aide" },
    { "Select Next Entry", "Ligne suivante" },
    { "Select Previous Entry", "Ligne précédente" },
    { "Screenshot", "Capture d'écran" },
    { "Volume Down", "Baisser le son" },
    { "Volume Up", "Monter le son" },
    { "Movie capture (if enabled)", "Capture vidéo (si activée)" },
    { "Pause Race", "Pause" },
    { "Quit (without saving)", "Quitter (sans enregistrer)" },
    { "Ready", "Prêt" },
    { "Skip pre-start", "Passer l'attente du départ" },
    { "Stop current race", "Arrêter la course" },
    { "Accelerate time", "Accélérer le temps" },
    { "Slow down time", "Ralentir le temps" },
    { "Restore real time", "Vitesse normale" },
    { "Hide / Show mouse cursor", "Afficher / cacher la souris" },
    { "Mirror", "Rétroviseur" },
    { "Toggle OSG Stats", "Mesures d'affichage" },
    { "Toggle HUD", "Afficher / cacher les informations" },
    { "Toggle HUD edit mode", "Déplacer les informations" },
    { "Toggle HUD laptimeWidget", "Temps au tour" },
    { "Toggle HUD carinfoWidget", "État de la voiture" },
    { "Toggle HUD boardWidget", "Classement" },
    { "Toggle HUD driverinputWidget", "Volant et pédales" },
    { "Toggle HUD deltaWidget", "Écart au meilleur tour" },
    { "Toggle HUD dashitemsWidget", "Tableau de bord" },
    { "Toggle HUD raceinfoWidget", "Informations de course" },
    { "Toggle HUD textFPSWidget", "Images par seconde" },
    { "Toggle HUD tiresWidget", "Pneus" },
    { "Toggle HUD gforceWidget", "Accélérations (G)" },
    { "Toggle HUD graphFPSWidget", "Courbe : images par seconde" },
    { "Toggle HUD graphSpeedWidget", "Courbe : vitesse" },
    { "Toggle HUD graphFFBWidget", "Courbe : retour de force" },
    { "Toggle HUD graphInputsWidget", "Courbe : commandes" },
    { "Move seat up", "Monter le siège" },
    { "Move seat down", "Baisser le siège" },
    { "Move seat left", "Siège à gauche" },
    { "Move seat right", "Siège à droite" },
    { "Move seat forward", "Avancer le siège" },
    { "Move seat backward", "Reculer le siège" },
    { "Split Screen", "Partager l'écran" },
    { "Unsplit Screen", "Un seul écran" },
    { "Split Screen Arrangement", "Disposition des écrans" },
    { "Next (split) Screen", "Écran suivant" },
    { "3rd Person Views", "Vues de derrière" },
    { "Action Cam Views", "Caméras embarquées" },
    { "All Circuit Views", "Vues du circuit" },
    { "Helicopter Views", "Vues d'hélicoptère" },
    { "Persp Car View", "Vue en perspective" },
    { "Side Car Views", "Vues de côté" },
    { "TV Camera Views", "Caméras de télévision" },
    { "TV Director View", "Réalisateur télé" },
    { "Up Car View", "Vues de dessus" },
    { "Zoom Default", "Zoom normal" },
    { "Zoom In", "Zoom avant" },
    { "Zoom Minimum", "Zoom minimum" },
    { "Zoom Maximum", "Zoom maximum" },
    { "Zoom Out", "Zoom arrière" }
};

const char *gfuiFrench(const char *text)
{
    static std::map<std::string, const char *> known;

    if (known.empty())
        for (size_t i = 0; i < sizeof(Texts) / sizeof(Texts[0]); i++)
            known[Texts[i][0]] = Texts[i][1];

    if (!text || !*text)
        return text;

    const std::map<std::string, const char *>::const_iterator it = known.find(text);

    return it == known.end() ? text : it->second;
}
