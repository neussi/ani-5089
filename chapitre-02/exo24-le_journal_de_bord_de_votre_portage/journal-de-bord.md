# Journal de bord du portage et des builds Nkentseu / Jenga

## Entrée 1 — Syntaxe de sélection de cible dans Jenga
Symptôme : `Unknown argument: NKXRDemo` puis `Unknown argument: -p` lors du lancement de `jenga build`.
J'ai cru : Que Jenga acceptait directement le nom du projet en argument positionnel ou l'option `-p` comme Cargo ou CMake.
C'était : L'option exacte attendue par `jenga build` est `--target NKXRDemo` (ou `--project NKXRDemo`).
Temps perdu : 3 minutes

## Entrée 2 — Édition de liens Vulkan sur NKXRDemo sous Linux
Symptôme : `undefined reference to nkentseu::NkVulkanDevice::GetVkImage(unsigned long long) const` à l'édition de liens de `NKXRDemo`.
J'ai cru : Que `NKXRDemo` compilait et se liait tel quel avec les bibliothèques précompilées du workspace.
C'était : `NKRHI.a` dans `Build/Lib/Debug-Linux` avait été compilée sans le support Vulkan actif pour `GetVkImage`, alors que `NKXRDemo.jenga` définissait `NK_RHI_VK_ENABLED` uniquement sur l'exécutable.
Temps perdu : 8 minutes

## Entrée 3 — En-tête `glad/glx.h` introuvable lors de la compilation manuelle
Symptôme : `fatal error: 'glad/glx.h' file not found` dans `NKRHI/Core/NkDeviceInitInfo.h` lors de la compilation de `fabrique.cpp`.
J'ai cru : Que les en-têtes de `NKGlad` se trouvaient dans `Kernel/Runtime/NKGlad/src` comme les autres modules `Kernel/`.
C'était : Les en-têtes GLAD sont rangés dans `Externals/Libs/NKGlad/include`, qu'il faut ajouter explicitement aux chemins d'inclusion (`-I`).
Temps perdu : 4 minutes

## Entrée 4 — Captures PNG entièrement noires (14 Ko) sous NKRenderer
Symptôme : `simulateur.png` et `casque.png` sortent entièrement noires (14 Ko) sans erreur fatale, avec l'avertissement `[NkShaderLibrary] 'Render2D' : fichier absent (Resources/NKRenderer/Shaders/...)`.
J'ai cru : Que le problème venait uniquement du nombre de frames avant la capture (`10` au lieu de `30`).
C'était : Deux causes cumulées : `devInfo.api` valait `0` (`NK_GFX_API_NONE`) au lieu de `device->GetApi()`, et le binaire était exécuté hors du dossier `Nkentseu/` où se trouve `Resources/NKRenderer/Shaders/`. Une fois lancé depuis `Nkentseu/` avec `device->GetApi()`, le rendu PBR sort à 49 Ko avec la scène complète.
Temps perdu : 10 minutes

## Entrée 5 — Repli OpenXR bloqué par un remplacement trop large
Symptôme : Lors du test du repli `NK_XR_BACKEND_OPENXR`, l'exécutable s'arrête avec le code de sortie `2` et journalise deux fois `[NKXR/OpenXR] Backend OpenXR non porte sur cette plateforme`.
J'ai cru : Que `NkXrSession::Create` refusait le backend simulateur après un premier échec OpenXR.
C'était : La commande `sed 's/NK_XR_BACKEND_SIMULATOR;/NK_XR_BACKEND_OPENXR;/'` avait remplacé non seulement le champ de configuration dans `nkmain`, mais aussi la ligne `fallback.backend = NK_XR_BACKEND_SIMULATOR;` dans `fabrique.cpp`.
Temps perdu : 5 minutes
