#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mod=$PWD/mod/pk3
if (( $# == 0 )); then
  lang=$(zenity --list --title="Melchior · Wolf3D" --text="Lingua / Language" --column=ID --column="Lingua / Language" --hide-column=1 --print-column=1 --width=370 --height=255 it Italiano en English) || exit 0
  if [[ $lang == it ]]; then
    labels=("Campagna originale" "Sala delle lanterne · Classica" "Sala delle lanterne · Luce attenuata" "Sala delle lanterne · Luce e lastre" "Officina · Esplorazione" "Officina · Combattimento" "Sala pompe · Laboratorio 008" "Fonderia · Mostra 009" "Fonderia · Combattimento 009" "010 · Cortile di prova" "010 · Cambio turno" "011 · Uniformi in mostra" "011 · Cortile di prova" "011 · Cambio turno" "012 · Originali animati" "013 · Uniformi rimasterizzate" "014 · Bestiario e campagna" "015 · Nemici e animazioni" "016 · Restauro pixel WL6" "017 · Dettaglio pixel dei nemici" "018 · Ritratti e rotazioni a 64 viste" "019 · Animazioni di combattimento" "020 · Armi in prima persona" "021 · Combattimento e caricatori" "022 · Squadre e coperture" "023 · Ambienti e Refettorio" "024 · Le tre officine" "025 · Quartieri procedurali" "026 · Pattuglie e allarmi" "027 · Spedizione roguelike" "028 · Inventario e talenti" "029 · Incursioni speciali" "030 · Impianto industriale" "031 · Fabbrica abbandonata" "032 · Sabotaggio tattico" "033 · Blackout e incendi" "034 · Fuoco, acqua e traguardi" "035 · Vetri e rottami" "036 · Varchi tattici" "037 · Passi nelle ombre" "038 · Tracce e sospetti" "039 · Mani in azione" "040 · Luce e impugnature" "041 · Prese e resistenza")
    title="Scegli una partita"
  else
    labels=("Original campaign" "Lantern Hall · Classic" "Lantern Hall · Distance shading" "Lantern Hall · Shading and tiles" "Foundry · Explore" "Foundry · Combat" "Pump Room · Lab 008" "Forge · Showcase 009" "Forge · Combat 009" "010 · Test courtyard" "010 · Shift change" "011 · Uniform showcase" "011 · Test courtyard" "011 · Shift change" "012 · Animated originals" "013 · Remastered uniforms" "014 · Bestiary and campaign" "015 · Enemies and animation" "016 · WL6 pixel restoration" "017 · Enemy pixel detail" "018 · Portraits and 64 views" "019 · Combat animations" "020 · First-person weapons" "021 · Combat and magazines" "022 · Squads and cover" "023 · Environments and refectory" "024 · Three Workshops" "025 · Procedural districts" "026 · Patrols and alarms" "027 · Roguelike expedition" "028 · Inventory and talents" "029 · Special raids" "030 · Industrial complex" "031 · Abandoned factory" "032 · Tactical sabotage" "033 · Blackouts and fires" "034 · Fire, water and achievements" "035 · Glass and debris" "036 · Tactical breaches" "037 · Footsteps in shadow" "038 · Traces and suspicion" "039 · Hands in action" "040 · Light and grip" "041 · Grip and resistance")
    title="Choose a game"
  fi
  map=$(zenity --list --title="Melchior · Wolf3D" --text="$title" --column=ID --column="Wolf3D" --hide-column=1 --print-column=1 --width=480 --height=525 base "${labels[0]}" MEL01 "${labels[1]}" MEL02 "${labels[2]}" MEL03 "${labels[3]}" visita "${labels[4]}" azione "${labels[5]}" pompe "${labels[6]}" mostra009 "${labels[7]}" azione009 "${labels[8]}" cortile010 "${labels[9]}" azione010 "${labels[10]}" mostra011 "${labels[11]}" cortile011 "${labels[12]}" azione011 "${labels[13]}" originali012 "${labels[14]}" remaster013 "${labels[15]}" bestiario014 "${labels[16]}" bestiario015 "${labels[17]}" restauro016 "${labels[18]}" incisione017 "${labels[19]}" ritratti018 "${labels[20]}" gesti019 "${labels[21]}" armi020 "${labels[22]}" armi021 "${labels[23]}" tattica022 "${labels[24]}" ambiente023 "${labels[25]}" stanze024 "${labels[26]}" quartieri025 "${labels[27]}" allerta026 "${labels[28]}" spedizione027 "${labels[29]}" zaino028 "${labels[30]}" incursioni029 "${labels[31]}" impianto030 "${labels[32]}" abbandono031 "${labels[33]}" sabotaggio032 "${labels[34]}" blackout033 "${labels[35]}" propagazione034 "${labels[36]}" rottami035 "${labels[37]}" varchi036 "${labels[38]}" ombre037 "${labels[39]}" tracce038 "${labels[40]}" gesti039 "${labels[41]}" presa040 "${labels[42]}" contatto041 "${labels[43]}") || exit 0
  if [[ $map == quartieri025 || $map == allerta026 || $map == spedizione027 || $map == zaino028 || $map == incursioni029 || $map == impianto030 || $map == abbandono031 || $map == sabotaggio032 || $map == blackout033 || $map == propagazione034 || $map == rottami035 || $map == varchi036 || $map == ombre037 || $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 ]];then
    if [[ $lang == it ]];then
      q=("Modalità" "Esplorazione" "Combattimento" "Comandi" "WASD e mouse · E usa, R ricarica" "Classici" "Seme da 0 a 4294967295" "Accendi la caldaia nella sala della chiave d’oro. Oltre la porta, usa il pozzo per la chiave d’argento." "Seme non valido")
    else
      q=("Mode" "Explore" "Combat" "Controls" "WASD and mouse · E use, R reload" "Classic" "Seed from 0 to 4294967295" "Light the furnace in the gold key room. Beyond the door, use the well for the silver key." "Invalid seed")
    fi
    page=27
    if [[ $map == allerta026 || $map == spedizione027 || $map == zaino028 || $map == incursioni029 || $map == impianto030 || $map == abbandono031 || $map == sabotaggio032 || $map == blackout033 || $map == propagazione034 || $map == rottami035 || $map == varchi036 || $map == ombre037 || $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 ]];then
      page=28
      if [[ $lang == it ]];then q[7]="Scegli Combattimento e regole Avanzate per le pattuglie. ${q[7]}"
      else q[7]="Select Combat and Advanced rules for patrols. ${q[7]}";fi
    fi
    if [[ $map == spedizione027 || $map == zaino028 || $map == incursioni029 || $map == impianto030 || $map == abbandono031 || $map == sabotaggio032 || $map == blackout033 || $map == propagazione034 || $map == rottami035 || $map == varchi036 || $map == ombre037 || $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 ]];then
      page=29
      if [[ $lang == it ]];then q[7]="Tre piani consecutivi, una vita. Scegli 1-3, P per le abilità, H per i kit. Attiva la caldaia prima del pozzo."
      else q[7]="Three floors, one life. Choose 1-3, P for skills, H for kits. Start the furnace before using the well.";fi
    fi
    if [[ $map == zaino028 || $map == incursioni029 || $map == impianto030 || $map == abbandono031 || $map == sabotaggio032 || $map == blackout033 || $map == propagazione034 || $map == rottami035 || $map == varchi036 || $map == ombre037 || $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 ]];then
      page=30
      if [[ $lang == it ]];then q[7]="Tre piani, una vita. I apre lo zaino, T nello zaino sceglie il talento dal livello 2. P abilità, H kit. Attiva la caldaia prima del pozzo."
      else q[7]="Three floors, one life. I opens inventory, T inside selects a talent from level 2. P skills, H kits. Start the furnace before using the well.";fi
    fi
    if [[ $map == incursioni029 || $map == impianto030 || $map == abbandono031 || $map == sabotaggio032 || $map == blackout033 || $map == propagazione034 || $map == rottami035 || $map == varchi036 || $map == ombre037 || $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 ]];then
      page=31
      if [[ $lang == it ]];then q[7]="Tre incursioni facoltative. J mostra incarichi e premi, I apre lo zaino. Cerca la porta segreta su ogni piano. Attiva la caldaia prima del pozzo."
      else q[7]="Three optional raids. J shows objectives and rewards, I opens inventory. Find each secret door. Start the furnace before using the well.";fi
    fi
    if [[ $map == impianto030 || $map == abbandono031 || $map == sabotaggio032 || $map == blackout033 || $map == propagazione034 || $map == rottami035 || $map == varchi036 || $map == ombre037 || $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 ]];then
      page=32
      if [[ $lang == it ]];then q[7]="Esplora i passaggi di servizio. Scegli grafica avanzata per le luci dinamiche. Attiva la caldaia prima del pozzo. J incarichi, I zaino."
      else q[7]="Explore the service passages. Choose advanced graphics for dynamic light. Start the furnace before using the well. J missions, I inventory.";fi
    fi
    if [[ $map == abbandono031 || $map == sabotaggio032 || $map == blackout033 || $map == propagazione034 || $map == rottami035 || $map == varchi036 || $map == ombre037 || $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 ]];then
      page=33
      if [[ $lang == it ]];then q[7]="Riattiva la caldaia e la pompa. Segui i rumori dei macchinari e osserva le luci di emergenza. J incarichi, I zaino."
      else q[7]="Restart the furnace and pump. Follow machinery sounds and check emergency lights. J missions, I inventory.";fi
    fi
    if [[ $map == sabotaggio032 || $map == blackout033 || $map == propagazione034 || $map == rottami035 || $map == varchi036 || $map == ombre037 || $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 ]];then
      page=34
      if [[ $lang == it ]];then q[7]="Usa il quadro, la leva e la valvola con E in WASD. Due colpi guastano il quadro. Attenzione alla griglia. J incarichi, I zaino."
      else q[7]="Use the panel, lever and valve with E in WASD. Two shots break the panel. Keep clear of the grate. J missions, I inventory.";fi
    fi
    if [[ $map == blackout033 || $map == propagazione034 || $map == rottami035 || $map == varchi036 || $map == ombre037 || $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 ]];then
      page=35
      if [[ $lang == it ]];then q[7]="E per isolare il settore. Un arco elettrico incendia le perdite. Le guardie possono riparare i guasti. Prova la grafica avanzata."
      else q[7]="E cuts local power. Arcs ignite spills. Guards can repair faults. Try advanced lighting.";fi
    fi
    if [[ $map == propagazione034 || $map == rottami035 || $map == varchi036 || $map == ombre037 || $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 ]];then
      page=36
      if [[ $lang == it ]];then q[7]="G per i 60 traguardi. Vicino ai quadri usa V per ventilare e F per spegnere. La condensa conduce la corrente. E per interagire in WASD."
      else q[7]="G opens the 60 achievements. Near panels use V to ventilate and F to extinguish. Wet ground conducts electricity. Use E in WASD.";fi
    fi
    if [[ $map == rottami035 || $map == varchi036 || $map == ombre037 || $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 ]];then
      page=37
      if [[ $lang == it ]];then q[7]="E apre le casse in WASD. I colpi rompono vetri e armadi. Allontanati dai barili rossi. I zaino, G traguardi, V ventola, F estintore."
      else q[7]="Use E in WASD to open crates. Shoot glass and lockers. Keep away from red drums. I inventory, G achievements, V fan, F extinguisher.";fi
    fi
    if [[ $map == varchi036 || $map == ombre037 || $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 ]];then
      page=38
      if [[ $lang == it ]];then q[7]="E in WASD apre le porte di servizio in silenzio. Spara o usa B da vicino su porte e muri crepati. Due cariche per piano. Allontanati entro 3 secondi. Il rumore attira le guardie."
      else q[7]="Use E in WASD to open service doors quietly. Shoot or press B up close on service doors and cracked walls. Two charges per floor. Move away within 3 seconds. Noise attracts guards.";fi
    fi
    if [[ $map == ombre037 || $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 ]];then
      page=39
      if [[ $lang == it ]];then q[7]="Tieni C per accovacciarti. Q lancia una moneta, tre per piano. Cerca le ombre e osserva le pattuglie. Scegli Azione, grafica e combattimento avanzati per provare la furtività."
      else q[7]="Hold C to crouch. Q throws a coin, three per floor. Stay in shadow and watch patrols. Choose action, advanced graphics and advanced combat for stealth.";fi
    fi
    if [[ $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 ]];then
      page=40
      if [[ $lang == it ]];then q[7]="Scegli Azione e combattimento avanzato. Tieni C dietro un soldato ignaro e premi Z. X trascina o lascia il caduto. L lo nasconde in un armadietto metallico. Attenzione agli occhi delle guardie."
      else q[7]="Choose Action and Advanced combat. Hold C behind an unaware soldier and press Z. X drags or drops the body. L hides it in a metal locker. Watch for suspicious guards.";fi
    fi
    if [[ $map == gesti039 || $map == presa040 || $map == contatto041 ]];then
      page=41
      if [[ $lang == it ]];then q[7]="Scegli Azione e combattimento avanzato. 1 estrae il coltello. E in WASD apre le porte. Q lancia una moneta. C + Z alle spalle, X trascina o lascia, L nasconde il corpo davanti a un armadietto."
      else q[7]="Choose Action and Advanced combat. 1 draws the knife. E in WASD opens doors. Q tosses a coin. Hold C and press Z from behind. X drags or releases. L hides the body at a locker.";fi
    fi
    if [[ $map == presa040 || $map == contatto041 ]];then
      page=42
      if [[ $lang == it ]];then q[7]+=" R ricarica. Seleziona grafica e combattimento avanzati per luce locale e rinculo."
      else q[7]+=" R reloads. Select advanced graphics and combat for local lighting and recoil.";fi
    fi
    if [[ $map == contatto041 ]];then
      page=43
      if [[ $lang == it ]];then q[7]="Con WASD premi E per porte normali, leve, quadri e rifornimenti. Tieni E per porte di servizio, casse e valvole. Rilascia prima dello scatto per annullare."
      else q[7]="With WASD tap E for regular doors, levers, panels and supplies. Hold E for service doors, crates and valves. Release before engagement to cancel.";fi
    fi
    play=$(zenity --list --title="${labels[page]}" --text="${q[7]}" --column=ID --column="${q[0]}" --hide-column=1 --print-column=1 --width=470 --height=290 visita "${q[1]}" azione "${q[2]}") || exit 0
    seed=$(zenity --entry --title="${labels[page]}" --text="${q[6]}" --entry-text=42) || exit 0
    [[ $seed =~ ^[0-9]{1,10}$ ]] && (( 10#$seed <= 4294967295 )) || { zenity --error --text="${q[8]}";exit 2; }
    controls=$(zenity --list --title="${labels[page]}" --column=ID --column="${q[3]}" --hide-column=1 --print-column=1 --width=435 --height=250 wasd "${q[4]}" classico "${q[5]}") || exit 0
  fi
  if [[ $map == quartieri025 || $map == allerta026 || $map == spedizione027 || $map == zaino028 || $map == incursioni029 || $map == impianto030 || $map == abbandono031 || $map == sabotaggio032 || $map == blackout033 || $map == propagazione034 || $map == rottami035 || $map == varchi036 || $map == ombre037 || $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 || $map == stanze024 || $map == visita || $map == azione || $map == pompe || $map == mostra009 || $map == azione009 || $map == cortile010 || $map == azione010 || $map == *011 || $map == originali012 || $map == remaster013 || $map == bestiario014 || $map == bestiario015 || $map == restauro016 || $map == incisione017 || $map == ritratti018 || $map == gesti019 || $map == armi020 || $map == armi021 || $map == tattica022 || $map == ambiente023 ]]; then
    if [[ $map == quartieri025 || $map == allerta026 || $map == spedizione027 || $map == zaino028 || $map == incursioni029 || $map == impianto030 || $map == abbandono031 || $map == sabotaggio032 || $map == blackout033 || $map == propagazione034 || $map == rottami035 || $map == varchi036 || $map == ombre037 || $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 || $map == stanze024 ]];then
      scenario=stanze
    elif [[ $map == restauro016 || $map == incisione017 || $map == ritratti018 || $map == gesti019 || $map == armi020 || $map == armi021 || $map == tattica022 || $map == ambiente023 ]]; then
      if [[ $lang == it ]]; then
        rooms=("Campagna originale rimasterizzata" "Chiostro · Pietra, luce e acqua" "Guardia, ufficiale e mitragliere" "Mutante e cane" "Comandanti" "Sosia, boss finale e fantasmi")
      else
        rooms=("Restored campaign" "Cloister · Stone, light and water" "Guard, officer and machine gunner" "Mutant and dog" "Commanders" "Decoy, final boss and ghosts")
      fi
      idx=18; if [[ $map == incisione017 ]]; then idx=19; elif [[ $map == ritratti018 ]]; then idx=20
      elif [[ $map == gesti019 || $map == armi020 || $map == armi021 || $map == tattica022 || $map == ambiente023 ]]; then
        idx=21
        if [[ $map == armi020 || $map == armi021 || $map == tattica022 || $map == ambiente023 ]]; then
          idx=22
          if [[ $lang == it ]]; then rooms[1]="Armeria · R per la ricarica visiva"; else rooms[1]="Armory · R for visual reload"; fi
        fi
        if [[ $map == armi021 || $map == tattica022 || $map == ambiente023 ]];then
          idx=23
          if [[ $lang == it ]];then rooms[1]="Armeria · Mitra, mitragliatrice e munizioni"; else rooms[1]="Armory · Machine gun, Gatling and ammo";fi
        fi
        if [[ $lang == it ]]; then rooms[2]="Poligono · Soldati al rallentatore"; rooms[3]="Poligono · Mutante e cane al rallentatore"
        else rooms[2]="Range · Soldiers in slow motion"; rooms[3]="Range · Mutant and dog in slow motion"; fi
      fi
      extra=()
      if [[ $map == tattica022 || $map == ambiente023 ]];then
        idx=24
        if [[ $lang == it ]];then extra=(yard "Cortile · Squadra di tre" mission "Cambio turno · Seme 43")
        else extra=(yard "Courtyard · Three soldiers" mission "Shift change · Seed 43");fi
      fi
      if [[ $map == ambiente023 ]];then
        idx=25
        if [[ $lang == it ]];then extra=(refettorio "Refettorio · Chiave e tesoro" "${extra[@]}")
        else extra=(refettorio "Refectory · Key and treasure" "${extra[@]}");fi
      fi
      scenario=$(zenity --list --title="${labels[idx]}" --text="$title" --column=ID --column="Wolf3D" --hide-column=1 --print-column=1 --width=465 --height=420 "${extra[@]}" campagna "${rooms[0]}" 0 "${rooms[1]}" 1 "${rooms[2]}" 2 "${rooms[3]}" 3 "${rooms[4]}" 4 "${rooms[5]}") || exit 0
    fi
    if [[ $map == bestiario014 || $map == bestiario015 ]]; then
      if [[ $lang == it ]]; then
        rooms=("Campagna rimasterizzata" "Cane e mutante" "Hans, Gretel e Schabbs" "Giftmacher e Fettgesicht" "Sosia e fasi del boss finale" "Fantasmi del livello segreto")
      else
        rooms=("Remastered campaign" "Dog and mutant" "Hans, Gretel and Schabbs" "Giftmacher and Fettgesicht" "Decoy and final boss phases" "Secret level ghosts")
      fi
      more=()
      heading=${labels[16]}
      if [[ $map == bestiario015 ]]; then
        heading=${labels[17]}
        more=(5 "Guardia, ufficiale e mitragliere")
        if [[ $lang == en ]]; then more=(5 "Guard, officer and machine gunner"); fi
      fi
      scenario=$(zenity --list --title="$heading" --text="$title" --column=ID --column="Wolf3D" --hide-column=1 --print-column=1 --width=450 --height=420 "${extra[@]}" campagna "${rooms[0]}" 0 "${rooms[1]}" 1 "${rooms[2]}" 2 "${rooms[3]}" 3 "${rooms[4]}" 4 "${rooms[5]}" "${more[@]}") || exit 0
    fi
    if [[ $map == originali012 || $map == remaster013 ]]; then
      scenario=$(zenity --list --title="Melchior · Wolf3D" --text="$title" --column=ID --column="Wolf3D" --hide-column=1 --print-column=1 --width=410 --height=255 mostra "${labels[11]#* · }" cortile "${labels[12]#* · }" azione "${labels[13]#* · }") || exit 0
    fi
    if [[ $map == visita || $map == azione ]]; then
      seed=$(zenity --entry --title="Melchior" --text="Seme / Seed (0 - 4294967295)" --entry-text=42) || exit 0
      [[ $seed =~ ^[0-9]{1,10}$ ]] && (( 10#$seed <= 4294967295 )) || { zenity --error --text="Seme non valido / Invalid seed"; exit 2; }
    fi
    if [[ $lang == it ]]; then
      gfx=("Grafica" "Avanzata · Luci e ombre" "Classica · Luce uniforme")
    else
      gfx=("Graphics" "Advanced · Lights and shadows" "Classic · Uniform lighting")
    fi
    if [[ $map == stanze024 ]];then
      if [[ $lang == it ]];then gfx[0]="Grafica · Usa la caldaia centrale, il pozzo a sinistra e il banco a destra. La porta d’argento è dietro la caldaia."
      else gfx[0]="Graphics · Use the central furnace, the well on the left and the bench on the right. The silver door is behind the furnace.";fi
    fi
    style=$(zenity --list --title="Melchior" --text="${gfx[0]}" --column=ID --column="${gfx[0]%% ·*}" --hide-column=1 --print-column=1 --width=410 --height=255 avanzata "${gfx[1]}" classica "${gfx[2]}") || exit 0
    if [[ $map == armi021 || $map == tattica022 || $map == ambiente023 || $map == stanze024 || $map == quartieri025 || $map == allerta026 || $map == spedizione027 || $map == zaino028 || $map == incursioni029 || $map == impianto030 || $map == abbandono031 || $map == sabotaggio032 || $map == blackout033 || $map == propagazione034 || $map == rottami035 || $map == varchi036 || $map == ombre037 || $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 ]];then
      if [[ $lang == it ]];then fight=("Combattimento" "Avanzata · Caricatori e rinculo" "Classica · Come nella 020")
      else fight=("Combat" "Advanced · Magazines and recoil" "Classic · As in 020");fi
      if [[ $map == allerta026 || $map == spedizione027 || $map == zaino028 || $map == incursioni029 || $map == impianto030 || $map == abbandono031 || $map == sabotaggio032 || $map == blackout033 || $map == propagazione034 || $map == rottami035 || $map == varchi036 || $map == ombre037 || $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 ]];then
        if [[ $lang == it ]];then fight[1]="Avanzata · Pattuglie e allarmi";else fight[1]="Advanced · Patrols and alarms";fi
      fi
      mode=$(zenity --list --title="Melchior" --text="${fight[0]}" --column=ID --column="${fight[0]}" --hide-column=1 --print-column=1 --width=430 --height=255 avanzata "${fight[1]}" classica "${fight[2]}") || exit 0
      if [[ $map == quartieri025 || $map == allerta026 || $map == spedizione027 || $map == zaino028 || $map == incursioni029 || $map == impianto030 || $map == abbandono031 || $map == sabotaggio032 || $map == blackout033 || $map == propagazione034 || $map == rottami035 || $map == varchi036 || $map == ombre037 || $map == tracce038 || $map == gesti039 || $map == presa040 || $map == contatto041 ]];then exec "strumenti/$map.sh" "$lang" "$seed" "$play" "$style" "$mode" "$controls";fi
      exec "strumenti/$map.sh" "$lang" "$scenario" "$style" "$mode"
    fi
    if [[ $map == bestiario014 || $map == bestiario015 || $map == restauro016 || $map == incisione017 || $map == ritratti018 || $map == gesti019 || $map == armi020 || $map == armi021 || $map == tattica022 || $map == ambiente023 ]]; then exec "strumenti/$map.sh" "$lang" "$scenario" "$style"; fi
    if [[ $map == pompe ]]; then exec strumenti/pompe008.sh "$lang" "$style" 128; fi
    if [[ $map == mostra009 ]]; then exec strumenti/fonderia009.sh "$lang" visita "$style"; fi
    if [[ $map == azione009 ]]; then exec strumenti/fonderia009.sh "$lang" azione "$style"; fi
    if [[ $map == cortile010 ]]; then exec strumenti/turno010.sh "$lang" cortile "$style"; fi
    if [[ $map == azione010 ]]; then exec strumenti/turno010.sh "$lang" azione "$style"; fi
    if [[ $map == originali012 || $map == remaster013 ]]; then exec "strumenti/$map.sh" "$lang" "$scenario" "$style"; fi
    if [[ $map == *011 ]]; then exec strumenti/uniformi011.sh "$lang" "${map%011}" "$style"; fi
    exec strumenti/officina.sh "$lang" "$seed" "$map" "$style"
  fi
else
  lang=${1:-}; map=${2:-}
  [[ $# -ge 2 ]] && shift 2
fi
[[ $lang =~ ^(it|en)$ && $map =~ ^(base|MEL0[123])$ ]] || { echo "Uso: $0 [it|en base|MEL01|MEL02|MEL03]"; exit 2; }
args=(--nowait)
if [[ $map != base ]]; then args+=(--tedlevel "$map" --file "$mod/lanterne.pk3"); fi
if [[ $lang == it ]]; then args+=(--file "$mod/italiano.pk3"); fi
exec strumenti/avvia-ecwolf.sh "${args[@]}" "$@"
