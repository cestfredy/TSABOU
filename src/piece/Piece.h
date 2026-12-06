// =============================================================================
//  src/piece/Piece.h
//
//  La salle informatique, rebâtie aux cotes mesurées par l'équipe.
//
//  Les cotes ne sont jamais écrites dans le code : elles sont lues dans
//  data/piece.txt, une cote par ligne ("nom valeur_en_metres"). Changer une
//  mesure, c'est changer une ligne de ce fichier, sans recompiler.
//
//  Repère (vu par quelqu'un qui entre et regarde vers le fond de la salle) :
//      x : du mur gauche (x = 0) au mur droit (x = longueur)
//      y : du sol (y = 0) au plafond (y = hauteur)
//      z : du mur du fond (z = 0, le tableau) au mur d'entrée (z = largeur)
//  Le simulateur pose la tête au milieu, à un mètre de l'entrée, regard vers -z.
// =============================================================================
#pragma once

#include "NKMath/NkVec.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"

namespace salle {

	using namespace nkentseu;
	using namespace nkentseu::renderer;

	// Toutes les cotes du plan, en mètres. Une cote absente du fichier reste
	// à zéro et la salle refuse de se construire (Charger rend false).
	struct Cotes {
		// La salle
		float32 longueur = 0.f;			   // mur d'entrée (et mur du fond), de coin à coin
		float32 largeur = 0.f;			   // mur gauche (et mur droit), de coin à coin
		float32 hauteur = 0.f;			   // sous plafond
		// La porte, dans le mur d'entrée (z = largeur)
		float32 porteLargeur = 0.f;
		float32 porteHauteur = 0.f;
		float32 porteDepuisCoin = 0.f;	   // du coin gauche au bord gauche de la porte
		// Les fenêtres, dans le mur droit (x = longueur)
		float32 fenetreLargeur = 0.f;
		float32 fenetreHauteur = 0.f;
		float32 fenetreAllege = 0.f;	   // du sol au bas de la fenêtre
		float32 fenetre1DepuisCoin = 0.f;  // du mur d'entrée au bord de la 1re fenêtre
		float32 fenetre2DepuisCoin = 0.f;  // du mur d'entrée au bord de la 2e fenêtre
		// Le tableau, sur le mur du fond (z = 0)
		float32 tableauLargeur = 0.f;
		float32 tableauHauteur = 0.f;
		float32 tableauDepuisSol = 0.f;
		float32 tableauDepuisCoin = 0.f;   // du coin gauche au bord gauche du tableau
	};

	// Cherche "nom valeur" dans un texte de cotes ou de réglages (# = commentaire).
	bool LireValeur(const NkString &texte, const char *nom, float32 &out);

	// Lit data/piece.txt. Rend false (et journalise la liste) si une cote manque
	// ou vaut zéro : on n'invente jamais une cote.
	bool Charger(const char *chemin, Cotes &cotes);

	// Soumet la salle vide aux cotes, et le mètre virtuel posé au sol.
	void Soumettre(NkRender3D *r3d, NkMeshSystem *meshes, const Cotes &cotes);

	// Où poser la tête au départ (au milieu, à un mètre de l'entrée).
	math::NkVec3f PositionDeDepart(const Cotes &cotes);

} // namespace salle
