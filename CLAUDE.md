dans legacy-code, j'ai recopié du code que j'avais et qui fonctionne (à peu près)
le reste ça doit être de la doc pour préparer mon projet
On remet le repo au propre, et il faudra corriger quelque-chose sur le legacy-code : j'avais utilisé les broches SDA/SCL par défaut pour les moteurs, donc au branchement un moteur se met à tourner, le temps de reconfigurer l'i2c sur les aurtes broches. J'ai déjà fait une carte proto avait ce wiring, je peux simplement utiliser une autre GPIO dispo à la place de SCL et garder tout le reste comme ça pour éviter le pb?
On peut tout déplacer, éventuellement supprimer des choses inutiles, etc... Tu me proposes avant de faire les choses effectivement :)

Le but ici : j'ai un chassis avec 4 moteurs pour des roues mecanum, je veux le contrôler avec une radio ELRS, j'aurais un retour vidéo FPV, et je vais monter un bras robot 6DOF (servos) dessus ensuite (via un pca9685 en i2c)
Peut-être un lidar en serial, mais je n'ai pas les docs, ni specs... A voir si on peu retrouver quelque-chose en regardant la sortie série.
