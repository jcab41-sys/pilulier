// =====================================================================
//  PILULIER AUTOMATIQUE – 7 jours x 3 prises (matin, midi, soir)
//  Carrousel 22 cases (case 0 = fermée) tourné par un moteur 24BYJ48
//  ESP32-S3 SuperMini + ULN2803 + écran TFT 1,8" ST7735 + TTP223
//  + MAX98357A / haut-parleur + 18650 (TP4056 + MT3608)
//  Imprimante : Creality K2 (PLA ou PETG, parois 3, remplissage 15 %)
//
//  PIÈCES (choisir avec  partie = "...")  :
//    "socle"      bac du bas : électronique, prise USB-C, 4 colonnes
//    "corps"      plateau du moteur + puits du carrousel + logement écran
//    "carrousel"  22 cases
//    "carrousel_textes"  jour + prise au fond des cases (2e couleur, voir 3MF)
//    "coupleur"   petite pièce entre l'axe du moteur et le carrousel
//                 (à imprimer en premier pour essayer sur l'axe : 5 min)
//    "couvercle"  ouverture de distribution + fenêtre écran + touche
//    "gabarit_moteur" plaque de 2 mm : axe + trous du moteur (vérif. 5 min)
//    "montage"    vue d'ensemble (ne pas imprimer)
//
//  (*) = cote PAS ENCORE MESURÉE sur tes pièces : à vérifier avant
//        d'imprimer (moteur 24BYJ48, ESP32, MT3608, support 18650,
//        TTP223, MAX98357A, épaisseur vitre écran).
// =====================================================================

partie = "montage"; // choisir la pièce

/* [Général] */
$fn  = 96;
eps  = 0.01;
jeu  = 0.3;          // jeu d'assemblage

/* [Carrousel] */
N        = 22;       // 21 cases (7 x 3) + 1 case fermée
R_car    = 74;       // rayon extérieur du carrousel
r_moyeu  = 22;       // rayon du moyeu central
car_h    = 21;       // hauteur du carrousel
car_fond = 1.6;
car_paroi= 1.6;      // parois entre cases (multiple de 0,4)
a_case   = 360 / N;

/* [Corps et socle] */
R_ext    = 86;       // rayon du dos arrondi
y_avant  = -128;     // bord avant (zone écran)
r_coin   = 14;       // arrondi des coins avant
paroi    = 2.4;
fond     = 2.4;      // fond du socle
h_elec   = 30;       // hauteur libre pour l'électronique sous le plateau
plateau  = 3;        // épaisseur du plateau moteur
R_puits  = R_car + 1.5;
rail_r   = 60;       // rail circulaire sur lequel glisse le carrousel
rail_h   = 3;
rail_l   = 2;
jeu_haut = 0.5;      // entre le dessus du carrousel et le couvercle
h_haut   = rail_h + car_h + jeu_haut;   // hauteur du puits au-dessus du plateau

// zone avant (sous le couvercle, autour de l'écran et de la touche)
av_x     = 66;                    // demi-largeur
av_y     = [y_avant + paroi + 2.6, -82];

/* [Butée d'origine : un ergot sur le bord du carrousel tourne dans une
    gorge du puits ; un bouchon dans la gorge sert de butée. Au démarrage
    le carrousel recule contre la butée = case 0 sous l'ouverture.
    L'ergot sous la gorge empêche aussi le carrousel de sortir quand on
    retourne le pilulier ; il ne sort que par l'encoche verticale.] */
erg_ep    = 3;       // largeur de l'ergot (sens de rotation)
erg_h     = 2.4;     // hauteur de l'ergot
erg_r     = R_car + 3.4;   // l'ergot dépasse jusqu'à ce rayon
gorge_r   = erg_r + 0.6;   // fond de la gorge
but_ep    = 3;       // largeur de la butée fixe
but_ang   = 90;      // position de la butée fixe (90 = au fond)
encoche_ang = -30;   // encoche verticale pour mettre/enlever le carrousel

/* [Moteur 24BYJ48 – lu sur tes photos (pied à coulisse, à 0,2-0,3 mm près)]
   L'axe est décentré : il est au centre du carrousel, le corps est décalé. */
mot_d       = 25.5;  // diamètre du corps (lu 25,4)
mot_h       = 19.5;  // hauteur du corps (lu 19,2)
mot_entraxe = 31;    // entraxe des 2 pattes (ta mesure : 31)
mot_trou    = 4;     // trou des pattes
mot_patte_ep= 1;
mot_axe_dy  = 6.4;   // distance axe <-> ligne des 2 trous (gabarit essayé : +1 mm)
mot_jeu     = 1.2;   // les trous des vis sont agrandis de ±1,2 mm dans tous les sens :
                     // on serre les vis APRÈS avoir posé le carrousel, l'axe se centre tout seul
axe_d       = 5;     // diamètre de l'axe (ta mesure)
axe_plat    = 3;     // largeur entre les 2 méplats (ta mesure)
bague_d     = 8;     // bague (palier) à la base de l'axe : Ø8 x 1 mm (ta mesure)
bague_h     = 1;     // le plateau a un trou Ø11 : elle y passe
axe_rond_h  = 3;     // au-dessus de la bague, l'axe est ROND sur 3 mm, puis 11 mm de méplats
axe_l       = 15;    // depuis le moteur : bague 1 + rond 3 + méplats 11 (ta mesure : 14 au-dessus de la bague)
mot_ang     = 0;     // orientation des pattes (0 = gauche-droite)
renfo_ep    = 3;     // = plateau : pas de lamage, l'axe de 13 mm est assez long

/* [Coupleur] */
cpl_hex  = 9;        // hexagone (sur plats) dans le moyeu
cpl_haut = 14;

/* [Écran TFT 1,8" 128x160 – mesures du boîtier RFID] */
tft_pcb   = [56.2, 35.0];  // carte bleue
tft_aa    = [35.04, 28.03];// zone affichée (fiche technique ST7735 1,8")
tft_aa_dx = 32.15 - 56.2/2;// centre de l'image / centre carte (vitre de 12,8 à 51,5 côté nappe)
tft_aa_dy = 0;             // (*) supposé centré en hauteur
tft_vitre = 2.8;           // (*) vitre + cadre blanc au-dessus de la carte
tft_c     = [-24, -103];   // centre de l'IMAGE sur le couvercle (nappe jaune à gauche)
tft_marge = 1.0;

/* [Touche TTP223 sous le couvercle] */
ttp_c     = [42, -103];
ttp_pcb   = [15.5, 11.5];  // (*) module TTP223 classique
ttp_ep    = 1.0;           // épaisseur du couvercle au-dessus du capteur

/* [Couvercle] */
couv_ep   = 2.4;

/* [Vis M3] */
r_vis = 82;
vis_corps = [[r_vis*cos(20), r_vis*sin(20)], [r_vis*cos(160), r_vis*sin(160)],
             [ 76, -118], [-76, -118]];   // corps -> socle (M3x20 par le haut)
vis_couv  = [[r_vis*cos(60), r_vis*sin(60)], [r_vis*cos(120), r_vis*sin(120)],
             [ 76, -90],  [-76, -90]];    // couvercle -> corps (M3x10)
pilote    = 2.5;    // avant-trou pour vis M3 auto-taraudeuse dans le plastique
passage   = 3.4;
tete      = 6.2;

/* [Électronique dans le socle (posée sur adhésif double face)] */
//      nom,          centre [x,y],   taille [x,y],   hauteur
elec = [
  ["18650",        [-14, -104],     [78, 22],       21],    // (*) support 18650 du commerce
  ["TP4056",       [86-2.4-14-0.5, -55], [28, 17.5],  5],     // HW-373 USB-C, prise contre la paroi droite
  ["MT3608",       [ 40, -76],      [36, 17],       8],     // (*)
  ["ESP32-S3",     [ 55, -102],     [23, 18.5],     6],     // (*) SuperMini
  ["ULN2803",      [-48, -55],      [40, 30],       12],    // (*) petite plaque à trous
  ["MAX98357A",    [-50, 25],       [19.5, 18],     5],     // (*)
  ["HP",           [-30, 55],       [28, 28],       6]      // (*) haut-parleur Ø28
];
usb_l = 9.6; usb_h = 3.8;   // découpe USB-C (prise du TP4056)

/* [Interrupteur de l'accu – paroi droite (même modèle que le lecteur RFID)] */
int_corps = [11.6, 5.4];    // longueur (le long de la paroi) x hauteur
int_prof  = 4.2;            // (*) épaisseur du corps vers l'intérieur
int_fente = [6.6, 3.4];     // fente du levier : course 3 + levier 3 + jeu
int_y     = -82;            // position le long de la paroi droite

// ---------------------------------------------------------------------
//  Altitudes (z = 0 sous le socle)
z_plat_bas  = fond + h_elec;           // dessous du plateau
z_plat_haut = z_plat_bas + plateau;    // dessus du plateau
z_car       = z_plat_haut + rail_h;    // dessous du carrousel
z_haut      = z_plat_haut + h_haut;    // dessus du corps = dessous du couvercle

// ---------------------------------------------------------------------
module empreinte(o = 0) {
    offset(r = o) hull() {
        circle(r = R_ext);
        for (sx = [-1, 1]) translate([sx * (R_ext - r_coin), y_avant + r_coin]) circle(r = r_coin);
        translate([-R_ext, -1]) square([2 * R_ext, 1]);
    }
}

module secteur(r1, r2, a1, a2) {
    pts = concat([for (a = [a1 : (a2 - a1) / 24 : a2]) r2 * [cos(a), sin(a)]],
                 [for (a = [a2 : -(a2 - a1) / 24 : a1]) r1 * [cos(a), sin(a)]]);
    polygon(pts);
}

module zone_avant() {
    translate([-av_x, av_y[0]]) square([2 * av_x, av_y[1] - av_y[0]]);
}

// ============================ SOCLE ==================================
module socle() {
    difference() {
        union() {
            difference() {
                linear_extrude(z_plat_bas) empreinte();
                translate([0, 0, fond]) linear_extrude(z_plat_bas) empreinte(-paroi);
            }
            // colonnes de fixation du corps
            for (p = vis_corps) translate([p[0], p[1], 0]) cylinder(d = 8, h = z_plat_bas);
            // cadre de l'interrupteur (collé à la colle chaude)
            for (sy = [-1, 1])
                translate([R_ext - paroi - int_prof - 1, int_y + sy * (int_corps[0]/2 + 0.2 + 0.6) - 0.6, fond - eps])
                    cube([int_prof + 1 + eps, 1.2, int_corps[1] + 1.5]);
            // butée du TP4056 (reprend l'effort quand on branche l'USB)
            tp = elec[1];
            translate([tp[1][0] - tp[2][0]/2 - 3, tp[1][1] - tp[2][1]/2 - 2, fond])
                cube([3, tp[2][1] + 4, 6]);
            for (sy = [-1, 1])
                translate([tp[1][0] - tp[2][0]/2 - 3, tp[1][1] + sy * (tp[2][1]/2 + 1) - 1, fond])
                    cube([tp[2][0] + 3, 2, 4]);
            // petites bordures de repérage des modules (2 mm)
            for (i = [2 : len(elec) - 1]) {
                e = elec[i];
                translate([e[1][0], e[1][1], fond]) linear_extrude(2)
                    difference() {
                        square([e[2][0] + 2*jeu + 2.4, e[2][1] + 2*jeu + 2.4], center = true);
                        square([e[2][0] + 2*jeu, e[2][1] + 2*jeu], center = true);
                        square([e[2][0] + 10, 8], center = true);   // passage des fils
                    }
            }
            // berceau 18650 (si support du commerce : il se pose dedans)
            b = elec[0];
            translate([b[1][0], b[1][1], fond]) linear_extrude(4)
                difference() {
                    square([b[2][0] + 2*jeu + 3.2, b[2][1] + 2*jeu + 3.2], center = true);
                    square([b[2][0] + 2*jeu, b[2][1] + 2*jeu], center = true);
                }
        }
        // vis par le haut : avant-trou dans les colonnes
        for (p = vis_corps) translate([p[0], p[1], fond + 1]) cylinder(d = pilote, h = 100);
        // prise USB-C du TP4056 (paroi droite)
        tp = elec[1];
        translate([R_ext - paroi - 1, tp[1][1], fond + 1.6 + 1.6])
            rotate([0, 90, 0]) hull() for (s = [-1, 1])
                translate([0, s * (usb_l - usb_h)/2, 0]) cylinder(d = usb_h, h = 10);
        // grille du haut-parleur dans le fond
        hp = elec[6];
        for (i = [-2 : 2], j = [-2 : 2]) if (i*i + j*j <= 5)
            translate([hp[1][0] + i * 4.5, hp[1][1] + j * 4.5, -1]) cylinder(d = 2.4, h = fond + 2, $fn = 16);
        // fente du levier de l'interrupteur + repère gravé
        translate([R_ext - paroi - 1, int_y - int_fente[0]/2, fond + int_corps[1]/2 - int_fente[1]/2])
            cube([paroi + 2, int_fente[0], int_fente[1]]);
        translate([R_ext - 0.5, int_y - 9, fond + int_corps[1] + 3.2]) rotate([90, 0, 90])
            linear_extrude(1) text("ACCU 0/I", size = 3, halign = "left", valign = "center");
        translate([R_ext - 0.5, -55 - 9, fond + 1.6 + 1.6 + usb_h/2 + 4]) rotate([90, 0, 90])
            linear_extrude(1) text("USB-C", size = 3, halign = "left", valign = "center");
        // aération
        for (i = [-3 : 3]) translate([i * 6 + 20, 40, -1]) hull() {
            cylinder(d = 2.4, h = fond + 2, $fn = 16);
            translate([0, 14, 0]) cylinder(d = 2.4, h = fond + 2, $fn = 16);
        }
    }
    // patins (4 petits plots, ou colle des patins caoutchouc dessous)
}

// ============================ CORPS ==================================
module moteur_trous() {   // positions des trous des pattes, repérées depuis l'axe
    rotate(mot_ang) for (s = [-1, 1]) translate([s * mot_entraxe/2, -mot_axe_dy]) children();
}
module moteur_corps_pos() { rotate(mot_ang) translate([0, -mot_axe_dy]) children(); }

module corps() {
    translate([0, 0, z_plat_bas]) difference() {
        union() {
            // plateau
            linear_extrude(plateau) empreinte();
            // paroi haute pleine autour du puits et de la zone avant
            translate([0, 0, plateau - eps]) linear_extrude(h_haut + eps)
                difference() {
                    empreinte();
                    circle(r = R_puits);
                    zone_avant();
                }
            // rail circulaire
            translate([0, 0, plateau - eps]) linear_extrude(rail_h + eps)
                difference() { circle(r = rail_r + rail_l/2); circle(r = rail_r - rail_l/2); }
        }
        // gorge de l'ergot (avec plafond à 45° pour l'impression), sauf à la butée
        b = but_ep / (2 * PI * R_puits) * 360;
        translate([0, 0, plateau + rail_h - 0.4]) rotate(but_ang)
            rotate_extrude(angle = 360 - b, $fn = 180)
                polygon([[R_puits - 1, 0], [gorge_r, 0], [gorge_r, erg_h + 0.8],
                         [R_puits - 1, erg_h + 0.8 + gorge_r - R_puits + 1]]);
        // encoche verticale pour passer l'ergot
        translate([0, 0, plateau + rail_h]) linear_extrude(h_haut)
            secteur(R_puits - 1, gorge_r, encoche_ang - 3, encoche_ang + 3);
        // lamage sous le plateau pour le moteur (rapproche l'axe du carrousel)
        translate([0, 0, -eps]) moteur_corps_pos()
            cylinder(d = mot_d + 1 + 2 * mot_jeu, h = plateau - renfo_ep);
        // passage de l'axe et du coupleur
        translate([0, 0, -1]) cylinder(d = 11, h = plateau + 2);
        // vis M3 du moteur (tête fraisée par le dessus, écrou sous la patte)
        // trous ronds agrandis (Ø5,8) : vis M3 tête cylindrique + rondelle large
        moteur_trous() oblong(mot_jeu) translate([0, 0, -1]) cylinder(d = passage, h = plateau + 2);
        // passage des fils de l'écran et de la touche
        translate([-6, -95, -1]) linear_extrude(plateau + 2) square([24, 9], center = true);
        // vis corps -> socle : puits pour la tête, M3x20
        for (p = vis_corps) translate([p[0], p[1], 0]) {
            translate([0, 0, -1]) cylinder(d = passage, h = 100);
            translate([0, 0, 9]) cylinder(d = tete, h = 100);
        }
        // vis couvercle -> corps : avant-trou
        for (p = vis_couv) translate([p[0], p[1], plateau + h_haut - 12]) cylinder(d = pilote, h = 13);
    }
}

// trou rond agrandi de l mm tout autour (le moteur peut glisser dans tous les sens)
module oblong(l) { hull() for (a = [0 : 30 : 359]) translate([l * cos(a), l * sin(a), 0]) children(); }

// gabarit de perçage du moteur : plaque de 2 mm à poser sur le moteur pour
// vérifier l'axe et les trous avant d'imprimer le corps (5 min)
module gabarit_moteur() {
    difference() {
        hull() {
            moteur_trous() cylinder(d = 9, h = 2);
            cylinder(d = 9, h = 2);
            moteur_corps_pos() cylinder(d = mot_d, h = 2);
        }
        translate([0, 0, -1]) cylinder(d = axe_d + 0.3, h = 4);                    // l'axe est rond à cet endroit
        translate([0, 0, -1]) cylinder(d = bague_d + 1, h = 1 + bague_h + 0.3);   // bague sous l'axe
        moteur_trous() oblong(mot_jeu) translate([0, 0, -1]) cylinder(d = passage, h = 4);
        translate([0, 0, 1.4]) moteur_corps_pos() difference() {
            cylinder(d = mot_d + 0.6, h = 1); cylinder(d = mot_d - 0.2, h = 1); }
    }
}

// ============================ CARROUSEL ==============================
// case k centrée sur l'angle local -90 - k*a ; quand le carrousel a tourné
// de k*a (sens trigo, vu de dessus) la case k est sous l'ouverture (avant).
module carrousel() {
    translate([0, 0, z_car]) difference() {
        union() {
            difference() {
                cylinder(r = R_car, h = car_h);
                for (k = [1 : N - 1]) {
                    c = -90 - k * a_case;
                    dA = (car_paroi / 2) / (2 * PI * r_moyeu) * 360;
                    translate([0, 0, car_fond])
                        linear_extrude(car_h)
                            offset(r = 1.2) offset(delta = -1.2)
                            difference() {
                                secteur(r_moyeu + car_paroi, R_car - car_paroi,
                                        c - a_case/2, c + a_case/2);
                                // parois radiales d'épaisseur constante
                                for (s = [-1, 1]) rotate(c + s * a_case/2)
                                    translate([0, -car_paroi/2]) square([R_car + 1, car_paroi]);
                            }
                }
            }
            // ergot : à l'origine (rotation 0) il touche la butée fixe par le côté trigo
            linear_extrude(erg_h)
                secteur(R_car - 1, erg_r, but_ang, but_ang + erg_ep / (2*PI*erg_r) * 360);
        }
        // logement hexagonal du coupleur
        translate([0, 0, -1]) cylinder(d = cpl_hex / cos(30) + 2*jeu, h = cpl_haut + 1, $fn = 6);
    }
}

// Textes au fond des cases (2e couleur avec le CFS) : « LUN MATIN »...
txt_h   = 0.6;       // relief (3 couches de 0,2)
txt_t   = 4.2;       // hauteur des lettres
JOURS_C = ["LUN", "MAR", "MER", "JEU", "VEN", "SAM", "DIM"];
PRISES_C = ["MATIN", "MIDI", "SOIR"];
module carrousel_textes() {
    translate([0, 0, z_car + car_fond])
    for (k = [1 : N - 1]) {
        c = -90 - k * a_case;
        j = floor((k - 1) / 3); p = (k - 1) % 3;
        // texte le long du rayon, qui se lit du bord vers le centre
        rotate(c) translate([(r_moyeu + R_car) / 2 + 1, 0, 0]) rotate(180)
            linear_extrude(txt_h + eps)
                text(str(JOURS_C[j], " ", PRISES_C[p]), size = txt_t, font = "Liberation Sans:style=Bold",
                     halign = "center", valign = "center");
    }
}

// ============================ COUPLEUR ===============================
module profil_axe(d, plat) {
    intersection() {
        circle(d = d, $fn = 48);
        if (plat > 0) square([plat, d + 1], center = true); else circle(d = d + 1);
    }
}
cpl_bas = z_car - z_plat_haut - 0.4;      // partie sous le carrousel
module coupleur() {
    saillie = axe_l - renfo_ep;            // l'axe dépasse du plateau de...
    translate([0, 0, z_plat_haut + 0.4]) difference() {
        union() {
            translate([0, 0, cpl_bas]) cylinder(d = cpl_hex / cos(30), h = cpl_haut - 1, $fn = 6);
            cylinder(d = 10, h = cpl_bas + eps);
        }
        // logement de l'axe : forme à méplats (jeu 0,1)...
        translate([0, 0, -eps]) linear_extrude(saillie - 0.4 - 0.5)
            offset(delta = 0.1) profil_axe(axe_d, axe_plat);
        // ...et rond en bas, là où l'axe n'a pas encore ses méplats
        translate([0, 0, -eps]) cylinder(d = axe_d + 0.3, h = max(0.01, bague_h + axe_rond_h + 0.3 - (renfo_ep + 0.4)));
    }
}

// ============================ COUVERCLE ==============================
tft_pcb_c = [tft_c[0] - tft_aa_dx, tft_c[1] - tft_aa_dy];
module couvercle() {
    translate([0, 0, z_haut]) {
        difference() {
            union() {
                linear_extrude(couv_ep) empreinte();
                // cadre de l'écran (sous le couvercle)
                translate([tft_pcb_c[0], tft_pcb_c[1], -(tft_vitre + 1.6 + 1.2)])
                    linear_extrude(tft_vitre + 1.6 + 1.2 + eps) difference() {
                        square([tft_pcb[0] + 2*jeu + 2.4, tft_pcb[1] + 2*jeu + 2.4], center = true);
                        square([tft_pcb[0] + 2*jeu, tft_pcb[1] + 2*jeu], center = true);
                        translate([-tft_pcb[0]/2, 0]) square([8, 26], center = true);  // nappe
                        translate([ tft_pcb[0]/2, 0]) square([8, 26], center = true);  // broches
                    }
                // appuis de la carte (hors vitre)
                for (sx = [-1, 1], sy = [-1, 1])
                    translate([tft_pcb_c[0] + sx * (tft_pcb[0]/2 - 3), tft_pcb_c[1] + sy * (tft_pcb[1]/2 - 1.6),
                               -tft_vitre])
                        linear_extrude(tft_vitre + eps) square([4, 3.2], center = true);
                // cadre de la touche TTP223
                translate([ttp_c[0], ttp_c[1], -3]) linear_extrude(3 + eps) difference() {
                    square([ttp_pcb[0] + 2*jeu + 2.4, ttp_pcb[1] + 2*jeu + 2.4], center = true);
                    square([ttp_pcb[0] + 2*jeu, ttp_pcb[1] + 2*jeu], center = true);
                    translate([0, -ttp_pcb[1]/2]) square([8, 4], center = true);
                }
            }
            // ouverture de distribution (case sous l'avant)
            translate([0, 0, -1]) linear_extrude(couv_ep + 2)
                offset(r = 1) offset(delta = -1)
                secteur(r_moyeu + car_paroi + 0.5, R_car - car_paroi - 0.5,
                        -90 - a_case/2 + 2.2, -90 + a_case/2 - 2.2);
            // chanfrein de l'ouverture
            translate([0, 0, couv_ep - 1]) linear_extrude(1 + eps, scale = 1)
                offset(r = 1) secteur(r_moyeu + car_paroi + 0.5, R_car - car_paroi - 0.5,
                        -90 - a_case/2 + 2.2, -90 + a_case/2 - 2.2);
            // fenêtre de l'écran (chanfreinée)
            translate([tft_c[0], tft_c[1], -1])
                linear_extrude(couv_ep + 2) square([tft_aa[0] + 2*tft_marge, tft_aa[1] + 2*tft_marge], center = true);
            translate([tft_c[0], tft_c[1], couv_ep - 1.2])
                linear_extrude(1.2 + eps, scale = [(tft_aa[0] + 2*tft_marge + 2.4)/(tft_aa[0] + 2*tft_marge),
                                                   (tft_aa[1] + 2*tft_marge + 2.4)/(tft_aa[1] + 2*tft_marge)])
                    square([tft_aa[0] + 2*tft_marge, tft_aa[1] + 2*tft_marge], center = true);
            // touche : couvercle aminci dessous + anneau gravé dessus
            translate([ttp_c[0], ttp_c[1], -1]) linear_extrude(1 + couv_ep - ttp_ep)
                square([ttp_pcb[0] + 2*jeu, ttp_pcb[1] + 2*jeu], center = true);
            translate([ttp_c[0], ttp_c[1], couv_ep - 0.6]) difference() {
                cylinder(d = 14, h = 1); cylinder(d = 12.4, h = 1);
            }
            // vis
            for (p = vis_couv) translate([p[0], p[1], -1]) {
                cylinder(d = passage, h = 10);
                translate([0, 0, couv_ep + 1 - 1.7]) cylinder(d1 = passage, d2 = 6.4, h = 1.7 + eps);
            }
            // flèche au-dessus de l'ouverture (gravée)
            translate([0, -R_car - 2, couv_ep - 0.6]) linear_extrude(1)
                polygon([[-4, 0], [4, 0], [0, 5]]);
        }
    }
}

// ============================ MONTAGE ================================
module electronique_fantome() {
    for (e = elec) translate([e[1][0], e[1][1], fond + 0.1])
        color("seagreen", 0.6) linear_extrude(e[3]) square(e[2], center = true);
    // moteur
    color("silver", 0.8) translate([0, 0, z_plat_haut - renfo_ep - mot_h]) moteur_corps_pos()
        cylinder(d = mot_d, h = mot_h);
    // écran
    color("royalblue", 0.8) translate([tft_pcb_c[0], tft_pcb_c[1], z_haut - tft_vitre - 1.6])
        linear_extrude(1.6) square(tft_pcb, center = true);
}

module montage() {
    color("ivory") socle();
    color("lightgray") corps();
    color("orange") carrousel();
    color("black") carrousel_textes();
    color("red") coupleur();
    color("white", 0.5) couvercle();
    electronique_fantome();
}

// position d'impression (chaque pièce posée sur le plateau)
if (partie == "socle")     socle();
if (partie == "corps")     translate([0, 0, -z_plat_bas]) corps();
if (partie == "carrousel") translate([0, 0, -z_car]) carrousel();   // fond sur le plateau
if (partie == "carrousel_textes") translate([0, 0, -z_car]) carrousel_textes();   // 2e couleur
if (partie == "coupleur")  translate([0, 0, -(z_plat_haut + 0.4)]) coupleur();
if (partie == "couvercle") translate([0, 0, z_haut + couv_ep]) rotate([180, 0, 0]) couvercle();   // face visible sur le plateau
if (partie == "gabarit_moteur") gabarit_moteur();
if (partie == "montage")   montage();
