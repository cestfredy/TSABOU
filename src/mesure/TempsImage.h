// =============================================================================
//  src/mesure/TempsImage.h
//
//  Le temps d'image, mesuré et non supposé. On chronomètre chaque tour de
//  boucle complet (de l'attente de trame à la fin de trame, rendu compris),
//  on écarte les premières trames (chargement des nuanceurs, caches froids),
//  puis on relève un échantillon fixe et on en tire moyenne, minimum, maximum
//  et 95e centile. Le résultat part dans le journal ET dans un fichier, avec
//  ce qu'il faut pour le reproduire : la machine, l'API graphique, la taille
//  de rendu par oeil et l'écart interpupillaire.
// =============================================================================
#pragma once

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"

namespace mesure {

	using namespace nkentseu;

	class TempsImage {
		public:
			// echauffement : trames ignorées au début ; echantillon : trames relevées.
			TempsImage(uint32 echauffement, uint32 echantillon) : mEchauffement(echauffement), mEchantillon(echantillon) {}

			// À appeler une fois par trame avec la durée du tour, en millisecondes.
			// Rend true à la trame où l'échantillon vient d'être complet.
			bool Ajouter(float32 ms) {
				++mVues;
				if (mVues <= mEchauffement || mDurees.Size() >= mEchantillon) return false;
				mDurees.PushBack(ms);
				return mDurees.Size() == mEchantillon;
			}

			bool Complet() const { return mDurees.Size() >= mEchantillon; }

			// Écrit le bilan dans le journal et dans le fichier donné.
			void Ecrire(const char *chemin, const char *machine, const char *api, uint32 oeilL, uint32 oeilH,
						float32 ipdMm) const {
				const uint32 n = uint32(mDurees.Size());
				if (n == 0) return;
				// Copie triée (tri par insertion : 600 valeurs, une seule fois).
				NkVector<float32> t;
				for (uint32 i = 0; i < n; ++i) t.PushBack(mDurees[i]);
				for (uint32 i = 1; i < n; ++i) {
					const float32 v = t[i];
					uint32 j = i;
					while (j > 0 && t[j - 1] > v) {
						t[j] = t[j - 1];
						--j;
					}
					t[j] = v;
				}
				float32 somme = 0.f;
				for (uint32 i = 0; i < n; ++i) somme += t[i];
				const float32 moyenne = somme / float32(n);
				const float32 p95 = t[(n * 95u) / 100u < n ? (n * 95u) / 100u : n - 1u];
				const NkString bilan = NkString::Format(
					"machine : %s\n"
					"api graphique : %s\n"
					"rendu par oeil : %ux%u, ecart interpupillaire : %.1f mm\n"
					"methode : duree de chaque tour de boucle complet (attente de trame -> fin de trame), "
					"%u trames ignorees puis %u trames relevees\n"
					"temps d'image moyen : %.2f ms (%.1f images/s)\n"
					"minimum : %.2f ms, maximum : %.2f ms, 95e centile : %.2f ms\n",
					machine, api, oeilL, oeilH, ipdMm, mEchauffement, n, moyenne, moyenne > 0.f ? 1000.f / moyenne : 0.f,
					t[0], t[n - 1], p95);
				logger.Infof("[Mesure] temps d'image :\n%s", bilan.CStr());
				if (NkFile::WriteAllText(chemin, bilan.CStr())) {
					logger.Infof("[Mesure] ecrit dans %s\n", chemin);
				} else {
					logger.Errorf("[Mesure] impossible d'ecrire %s\n", chemin);
				}
			}

		private:
			uint32 mEchauffement, mEchantillon;
			uint32 mVues = 0;
			NkVector<float32> mDurees;
	};

} // namespace mesure
