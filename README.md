# Mini-Shell: Rapport SAAB-JABER

## 1) Introduction

Ce projet consiste à implémenter un mini-shell Unix en C capable d’exécuter des commandes avec support des redirections, des pipes, de l’exécution en arrière-plan et d’une gestion minimale des signaux et des builtins.

---

## 2) Organisation du Code

### 2.1 Fichiers principaux

- **shell.c**
  - Contient la boucle principale.
  - Installe les handlers de signaux.
  - Appelle `readcmd()` puis `execution()`.

- **execcmd.c**
  - Implémente l’exécution des commandes (fork/exec), les pipes, redirections, expansion et gestion des jobs.
- **jobs.c**
  - Gère la table des jobs.
  - Fonctions d’ajout, suppression, recherche.
  - Gestion des identifiants de jobs.

---

### 2.2 Structures principales

- **struct cmdline**
  - Structure produite par `readcmd()`.
  - On a ajouté :
    - `background` : exécution en arrière-plan

- **job_t**
  - Représente un job.
  - Contient :
    - id
    - pid (leader du groupe)
    - statut (unused, foreground, background, stopped, done)
    - copie de la commande

- **job_tableau**
  - Tableau global contenant les jobs actifs.

---

## 3) Fonctionnalités Implémentées

### A) Exécution d’une commande simple

**Principe :**
- `fork()` pour créer un processus fils.
- `execvp()` dans le fils.
- Le père attend si exécution foreground.

**Implémentation :**
- `simplecmd()`
- `wait` indirect via gestion des jobs.
- Gestion des erreurs :
  - `ENOENT` → "command not found"
  - autres erreurs → `strerror(errno)`

---

### B) Redirections `<` et `>`

**Principe :**
- `open()` avec bons flags.
- `dup2()` pour rediriger stdin/stdout.
- `close()` des descripteurs inutiles.

**Implémentation :**
- Redirection effectuée dans le processus fils avant `execvp()`.
- `O_TRUNC`, `O_CREAT`, permissions 0644.

---

### C) Pipes `|`

**Principe :**
- Création de N−1 pipes.
- Chaînage dynamique :
  - stdin ← pipe précédent
  - stdout → pipe suivant
- Fermeture systématique des descripteurs inutiles.

**Implémentation :**
- `two_pipes()` pour 2 commandes.
- `multiple_pipes()` pour N commandes.
- Le premier processus devient leader du groupe.

---

### D) Exécution en arrière-plan `&`

**Principe :**
- Pas d’attente immédiate.
- Stockage du job.
- Nettoyage via `SIGCHLD`.

**Implémentation :**
- Ajout dans `tableau_global`.
- Affichage `[id] pid`.
- `waitpid(..., WNOHANG | WUNTRACED)` dans le handler.

---

### E) Gestion des Signaux

**Objectif :**
- Ctrl+C n’arrête pas le shell.
- Ctrl+Z suspend uniquement le job foreground.
- Nettoyage des processus fils terminés.

**Implémentation :**

- `SIGINT`
  → envoyé au groupe foreground via `Kill(-pid, SIGINT)`

- `SIGTSTP`
  → envoyé au groupe foreground via `Kill(-pid, SIGTSTP)`

- `SIGCHLD`
  → gestion des statuts via `waitpid`
  → suppression des jobs terminés
  → affichage “done” pour background

---

### F) Builtins

Implémentés :

- `cd`
- `quit`
- `jobs`
- `fg`
- `bg`

**Particularité :**
Les builtins sont exécutés dans le processus shell (pas via fork), notamment `cd`.

Détection via comparaison sur `argv[0]`.

---

### G) Expansion (`*`, `~`, `$VAR`)

**Principe :**
- Utilisation de `wordexp()`.
- Application avant exécution.
- Utilisation du flag `WRDE_NOCMD`.

---

## 4) Cas Limites Gérés

Plusieurs cas limites (commande vide, redirections invalides, etc.) sont gérés proprement.

---

## 5) Difficultés Techniques

- Sauvegarde des commandes qui doivent être afficher dans les messages des jobs, on a fait une deep copy avec copy_cmdline.
- Gestion mémoire pour l’expansion.
- Synchronisation minimale avec signaux et ces masquages.

---

## 6) Tests
Des tests automatiques (via sdriver.pl) et manuels ont été effectués pour vérifier l’exécution simple (test01_basic.txt), la gestion des commandes invalides (test02_invalid_commande.txt), les redirections (test03_redirections.txt), l’exécution en arrière-plan (test04_background.txt), le foreground (test05_foreground.txt), les pipes simples et multiples (test06_pipe.txt, test07_multi_pipe.txt) ainsi que le builtin cd (test08_cd_bonus.txt).
Note: le test de background ne fonctionne pas comme attendu a cause de sdriver mais manuellement ca marche

## 7) Conclusion

Le mini-shell implémente l’ensemble des fonctionnalités de base attendues :

- Exécution simple
- Pipes
- Redirections
- Background / Foreground
- Gestion minimale des signaux
- Builtins essentiels
- Expansion des arguments

Le projet met en pratique les mécanismes fondamentaux des systèmes Unix : gestion des processus, descripteurs de fichiers et signaux.

Des améliorations possibles incluent :
- Contrôle complet du terminal (`tcsetpgrp`) ex: gerer le job en manipulant les sub-processus une par une et aappeler une fonction de update_jobs chaque fois le pid change dans le handler
- Meilleure gestion mémoire
- Amélioration de l’interface utilisateur

---