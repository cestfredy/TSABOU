// =============================================================================
//  src/piece/Piece.cpp
//
//  Lecture des cotes et construction de la salle vide. Les murs sont des pavés
//  de 10 cm d'épaisseur posés À L'EXTÉRIEUR du volume intérieur : les cotes
//  mesurées sont des cotes intérieures (de mur à mur), et c'est l'intérieur que
//  la personne voit. Une ouverture (porte, fenêtre) est un trou : le mur est
//  découpé en morceaux autour d'elle, jamais recouvert.
// =============================================================================
#include "piece/Piece.h"

#include "NKFileSystem/NkFile.h"
#include "NKContainers/String/NkStringUtils.h"
#include "NKContainers/String/NkStringView.h"
#include "NKLogger/NkLog.h"

namespace salle {

	namespace {

		const float32 kEpaisseur = 0.10f; // épaisseur des murs (hors cote)

		struct Entree {
			const char *nom;
			float32 Cotes::*champ;
		};

		// Le nom de chaque cote dans data/piece.txt. L'ordre est celui du plan.
		const Entree kEntrees[] = {
			{ "longueur", &Cotes::longueur },
			{ "largeur", &Cotes::largeur },
			{ "hauteur", &Cotes::hauteur },
			{ "porte_largeur", &Cotes::porteLargeur },
			{ "porte_hauteur", &Cotes::porteHauteur },
			{ "porte_depuis_coin", &Cotes::porteDepuisCoin },
			{ "fenetre_largeur", &Cotes::fenetreLargeur },
			{ "fenetre_hauteur", &Cotes::fenetreHauteur },
			{ "fenetre_allege", &Cotes::fenetreAllege },
			{ "fenetre1_depuis_coin", &Cotes::fenetre1DepuisCoin },
			{ "fenetre2_depuis_coin", &Cotes::fenetre2DepuisCoin },
			{ "tableau_largeur", &Cotes::tableauLargeur },
			{ "tableau_hauteur", &Cotes::tableauHauteur },
			{ "tableau_depuis_sol", &Cotes::tableauDepuisSol },
			{ "tableau_depuis_coin", &Cotes::tableauDepuisCoin },
		};

		void Pave(NkRender3D *r3d, NkMeshSystem *meshes, const math::NkVec3f &centre, const math::NkVec3f &taille,
				  const math::NkVec3f &teinte, float32 rugosite = 0.9f) {
			if (taille.x <= 0.f || taille.y <= 0.f || taille.z <= 0.f) return;
			NkDrawCall3D dc;
			dc.mesh = meshes->GetCube();
			dc.transform = math::NkMat4f::Translate(centre) * math::NkMat4f::Scale(taille);
			dc.aabb = { { centre.x - taille.x * 0.5f, centre.y - taille.y * 0.5f, centre.z - taille.z * 0.5f },
						{ centre.x + taille.x * 0.5f, centre.y + taille.y * 0.5f, centre.z + taille.z * 0.5f } };
			dc.tint = teinte;
			dc.metallic = 0.f;
			dc.roughness = rugosite;
			r3d->Submit(dc);
		}

		// Une ouverture dans un mur, le long du mur : [debut, debut + largeur],
		// et en hauteur : [bas, haut].
		struct Ouverture {
			float32 debut, largeur, bas, haut;
		};

		// Un mur vertical de longueur L et de hauteur H, découpé autour de ses
		// ouvertures (triées par début). PoseMorceau(u0, u1, y0, y1) reçoit chaque
		// morceau plein dans le repère du mur (u le long du mur, y en hauteur).
		template <typename Poseur>
		void Decouper(float32 L, float32 H, const Ouverture *ouv, int n, Poseur PoseMorceau) {
			float32 u = 0.f;
			for (int i = 0; i < n; ++i) {
				PoseMorceau(u, ouv[i].debut, 0.f, H);								  // plein, avant l'ouverture
				PoseMorceau(ouv[i].debut, ouv[i].debut + ouv[i].largeur, 0.f, ouv[i].bas); // sous l'ouverture
				PoseMorceau(ouv[i].debut, ouv[i].debut + ouv[i].largeur, ouv[i].haut, H);  // au-dessus
				u = ouv[i].debut + ouv[i].largeur;
			}
			PoseMorceau(u, L, 0.f, H); // plein, jusqu'au coin
		}

	} // namespace

	bool LireValeur(const NkString &texte, const char *nomCherche, float32 &out) {
		// Une ligne : "nom valeur". Le reste de la ligne après # est un commentaire.
		const NkStringView tout(texte.CStr(), texte.Size());
		usize debut = 0;
		while (debut < tout.Size()) {
			usize fin = tout.Find('\n', debut);
			if (fin == NkStringView::npos) fin = tout.Size();
			NkStringView ligne = tout.SubStr(debut, fin - debut);
			debut = fin + 1;
			const usize diese = ligne.Find('#');
			if (diese != NkStringView::npos) ligne = ligne.SubStr(0, diese);
			ligne = ligne.Trimmed();
			const usize espace = ligne.Find(' ');
			if (espace == NkStringView::npos) continue;
			if (ligne.SubStr(0, espace) == NkStringView(nomCherche)) {
				return string::NkParseFloat(ligne.SubStr(espace + 1).Trimmed(), out);
			}
		}
		return false;
	}

	bool Charger(const char *chemin, Cotes &cotes) {
		cotes = Cotes{};
		const NkString texte = NkFile::ReadAllText(chemin);
		if (texte.Size() == 0) {
			logger.Errorf("[Piece] impossible de lire %s\n", chemin);
			return false;
		}
		for (const Entree &e : kEntrees) {
			float32 v = 0.f;
			if (LireValeur(texte, e.nom, v)) cotes.*(e.champ) = v;
		}
		int manquantes = 0;
		for (const Entree &e : kEntrees) {
			if (cotes.*(e.champ) <= 0.f) {
				logger.Errorf("[Piece] cote manquante ou nulle dans %s : %s\n", chemin, e.nom);
				++manquantes;
			}
		}
		if (manquantes > 0) return false;
		logger.Infof("[Piece] %d cotes lues : salle de %.2f x %.2f m, %.2f m sous plafond\n", int(sizeof(kEntrees) / sizeof(kEntrees[0])),
					 cotes.longueur, cotes.largeur, cotes.hauteur);
		return true;
	}

	math::NkVec3f PositionDeDepart(const Cotes &c) {
		// Au milieu de la salle, à un mètre du mur d'entrée, regard vers le fond (-z).
		return { c.longueur * 0.5f, 0.f, c.largeur - 1.0f };
	}

	void Soumettre(NkRender3D *r3d, NkMeshSystem *m, const Cotes &c) {
		const float32 L = c.longueur, W = c.largeur, H = c.hauteur, e = kEpaisseur;
		// Une teinte par mur, à peine différente : sans elle, les coins disparaissent
		// sous un éclairage uniforme et l'oeil ne lit plus la profondeur.
		const math::NkVec3f teinteFond{ 0.86f, 0.85f, 0.80f };
		const math::NkVec3f teinteEntree{ 0.84f, 0.83f, 0.79f };
		const math::NkVec3f teinteGauche{ 0.74f, 0.76f, 0.78f };
		const math::NkVec3f teinteDroite{ 0.80f, 0.78f, 0.72f };

		// Sol et plafond, débordant sous les murs.
		Pave(r3d, m, { L * 0.5f, -e * 0.5f, W * 0.5f }, { L + 2 * e, e, W + 2 * e }, { 0.55f, 0.52f, 0.48f });
		Pave(r3d, m, { L * 0.5f, H + e * 0.5f, W * 0.5f }, { L + 2 * e, e, W + 2 * e }, { 0.93f, 0.93f, 0.92f });

		// Mur d'entrée (z = W), percé de la porte. u = x, depuis le coin gauche.
		{
			const Ouverture porte{ c.porteDepuisCoin, c.porteLargeur, 0.f, c.porteHauteur };
			Decouper(L, H, &porte, 1, [&](float32 u0, float32 u1, float32 y0, float32 y1) {
				Pave(r3d, m, { (u0 + u1) * 0.5f, (y0 + y1) * 0.5f, W + e * 0.5f }, { u1 - u0, y1 - y0, e }, teinteEntree);
			});
		}
		// Mur droit (x = L), percé de deux fenêtres. u = distance au mur d'entrée,
		// donc z = W - u.
		{
			Ouverture fen[2] = { { c.fenetre1DepuisCoin, c.fenetreLargeur, c.fenetreAllege, c.fenetreAllege + c.fenetreHauteur },
								 { c.fenetre2DepuisCoin, c.fenetreLargeur, c.fenetreAllege, c.fenetreAllege + c.fenetreHauteur } };
			if (fen[1].debut < fen[0].debut) {
				const Ouverture t = fen[0];
				fen[0] = fen[1];
				fen[1] = t;
			}
			Decouper(W, H, fen, 2, [&](float32 u0, float32 u1, float32 y0, float32 y1) {
				Pave(r3d, m, { L + e * 0.5f, (y0 + y1) * 0.5f, W - (u0 + u1) * 0.5f }, { e, y1 - y0, u1 - u0 }, teinteDroite);
			});
		}
		// Mur gauche (x = 0) et mur du fond (z = 0), pleins.
		Pave(r3d, m, { -e * 0.5f, H * 0.5f, W * 0.5f }, { e, H, W }, teinteGauche);
		Pave(r3d, m, { L * 0.5f, H * 0.5f, -e * 0.5f }, { L + 2 * e, H, e }, teinteFond);

		// Le tableau, plaqué sur le mur du fond (2 cm d'épaisseur), depuis le coin gauche.
		Pave(r3d, m,
			 { c.tableauDepuisCoin + c.tableauLargeur * 0.5f, c.tableauDepuisSol + c.tableauHauteur * 0.5f, 0.01f },
			 { c.tableauLargeur, c.tableauHauteur, 0.02f }, { 0.12f, 0.25f, 0.18f }, 0.6f);

		// Le MÈTRE VIRTUEL : un mètre exactement, posé au sol à 30 cm du mur gauche,
		// en dix segments de 10 cm alternés jaune et noir. Il sert à vérifier à
		// l'oeil que la scène est à l'échelle 1 : on le compare à un vrai mètre.
		for (int i = 0; i < 10; ++i) {
			const math::NkVec3f teinte = (i % 2 == 0) ? math::NkVec3f{ 0.95f, 0.80f, 0.10f } : math::NkVec3f{ 0.08f, 0.08f, 0.08f };
			Pave(r3d, m, { 0.30f, 0.005f, W - 1.50f + 0.10f * float32(i) + 0.05f }, { 0.04f, 0.01f, 0.10f }, teinte, 0.5f);
		}
	}

} // namespace salle
