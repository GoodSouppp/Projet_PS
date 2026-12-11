# SimOS

Projet de **Programmation Système** développé en langage C. Il simule le fonctionnement d'un noyau de système d'exploitation gérant 8 cpus à l'aide d'IPC (segments de mémoire partagée, sémaphores, files de messages) et de signaux.

---

## Équipe & Dépôt

**[Maël BERDIEL & Martin CLAUDE]**
* **Dépôt GitHub :** [https://github.com/GoodSouppp/Projet_PS](https://github.com/GoodSouppp/Projet_PS)

---

### Fichiers du projet
- simos.h -> contient toutes les structures du projet
- fonctions.h -> gère les fonctions usuels d'utilisation des IPC et les listes de processus
- Shell.c -> gère la création des proccessus noyau et cpus, et envoie des messages au noyau pour gérer les commandes.
- Ordonanceur.c (le noyau) -> gère la création des processus (service et compute) et ordonance les processus sur les cpus disponibles
- cpu.c -> gère le fonctionnement d'un cpu, permet d'envoyer les processus attribué à un cpu au travail ou au repos
- task_compute.c -> gère les taches de type compute
- tasj_service.c -> gère les taches de type service
- Makefile -> compile le tout
---

## Compilation

Assurez-vous d'être dans le répertoire racine :

```bash
make        # Compile Shell, ordonanceur, cpu, task_compute et task_service
make re     # Nettoie et recompile l'intégralité du projet
make clean  # Supprime les fichiers objets (.o) et les exécutables
```

---

## Utilisation & Commandes du Shell

Lancez le shell d'administration :

```bash
./Shell
```

### Commandes disponibles

- boot : lance la simulation, met en place toutes les IPC n´ecessaires, cr´ee les processus noyau, CPUs...
- run compute <nb> <min> <max> : lance nb processus de type calcul qui lorsqu’ils seront ex´ecut´es com-
menceront par d´eterminer leur dur´ee d’ex´ecution en tirant al´eatoirement une valeur entre min et max
tics
- run service <nb> <w> <period> : lance nb processus de type service. Chacun de ces processus travaille
pendant w tics et se met en veille pendant period tics. Lors de leur mise en veille, ils ne doivent pas
monopoliser un CPU. Pour cela, le processus se stoppe lui-mˆeme et son CPU doit d´etecter qu’il a stopp´e.
Le CPU change l’´etat du processus en STATE IDLE. Le noyau doit ensuite s’apercevoir qu’un processus est
pass´e dans cet ´etat et c’est le noyau qui va d´ecompter le nombre de tics de sommeil et qui aura la charge
de “r´eveiller” le processus
2
- top : affiche un ´etat aussi pr´ecis que possible de la simulation. Vous pouvez enrichir le segment de m´emoire
partag´ee afin que certaines donn´ees ou statistiques que vous souhaitez afficher dans votre top soient
toujours prˆetes et ne n´ecessitent pas un recalcul. C’est principalement cette commande qui permettra de
scruter le bon d´eroulement de votre simulation `a des fins de d´ebogage, et pour moi `a des fins d’´evaluation.
Il est donc capital que le top affiche un ´etat complet
- cpu : affiche l’´etat de tous les CPUs, ou d’un seul CPU si on lui fournit un param`etre : cpu <id>
- pcb : affiche l’´etat de tous les processus, ou d’un seul si on lui fournit un param`etre : pcb <id>
- freeze : met en suspend toute la simulation, l’objectif est de pouvoir ensuite ex´ecuter un top pour regarder
tranquillement l’´etat de la simulation. Le shell doit donc pouvoir ex´ecuter les commandes top, cpu ou pcb
lorsque la simulation est suspendue
- resume : reprend la simulation o`u elle avait ´et´e suspendue
- stop <id> / cont <id> : stop ou fait reprendre le processus id
- shutdown : arrˆete (proprement) la simulation. Les processus sont d’abord arrˆet´es, puis les CPUs et enfin
le noyau, les IPC sont nettoy´ees
- quit : quitte le programme (apr`es un shutdown)
---

### Exemple de session

```text
>> boot
>> run compute 4 5 15
>> run service 2 3 6
>> top
>> freeze
>> resume
>> stop 4
>> cont 4
>> shutdown
>> quit
```

---

