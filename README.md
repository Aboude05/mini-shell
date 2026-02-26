# Rapport TPSHELL - JABER / SAAB - Groupe 4
## Introduction

Ce projet consiste à implémenter un mini shell Unix en langage C, capable d’exécuter des commandes système tout en assurant une gestion correcte des erreurs et des processus.

Le développement s’appuie sur les primitives systèmes vues en cours ainsi que sur les fonctions utilitaires de la bibliothèque **CS:APP** (telles que `Fork`, `Execvp`, `Waitpid`, etc.), permettant une gestion plus sûre des appels systèmes.

Le shell implémente les fonctionnalités principales suivantes :

- Exécution de commandes simples (ex : `ls`, `echo`, `sleep`)
- Gestion des redirections d’entrée et de sortie (`<`, `>`)
- Gestion des pipelines (`|`) entre plusieurs commandes
- Exécution de commandes en arrière-plan avec `&`
- Gestion des signaux (`SIGINT`, `SIGTSTP`, `SIGCHLD`)
- Nettoyage automatique des processus zombies
- Détection et gestion des erreurs syntaxiques dans la ligne de commande

L’objectif principal de ce projet est de comprendre en profondeur le modèle de processus Unix, la création et la synchronisation des processus (`fork`, `exec`, `wait`), la communication inter-processus via les pipes, ainsi que la gestion des signaux et des états des processus.

## Architecture générale

L’architecture du projet repose sur une séparation claire entre le **parsing** de la ligne de commande et son **exécution**.

Nous avons légèrement modifié le module `readcmd` afin d’ajouter la gestion du symbole `&` en fin de ligne. Plus précisément :

- Adaptation de la fonction de découpage des mots (`split_in_words`) pour reconnaître le token `&`
- Modification de `readcmd` pour ajouter un champ `background` dans la structure `cmdline`
- Détection des erreurs si `&` n’est pas placé en fin de commande

En parallèle, nous avons implémenté un module dédié à l’exécution, nommé `execcmd`, dont le rôle est d’exécuter les commandes contenues dans `l->seq`.

Ce module distingue :

- Les **commandes simples** (une seule commande sans pipe)
- Les **commandes composées** (plusieurs commandes reliées par des pipes)

Dans `shell.c`, la boucle principale se limite donc à :

1. Lire la ligne de commande avec `readcmd`
2. Vérifier les erreurs éventuelles
3. Appeler une fonction d’exécution `execute(l)` qui :
    - Identifie le type de commande (simple ou pipeline)
    - Lance les processus nécessaires
    - Gère les redirections
    - Applique la logique foreground ou background selon la présence de `&`

Cette organisation permet de garder un code modulaire, lisible et plus facile à maintenir.


