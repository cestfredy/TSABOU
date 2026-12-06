// =============================================================================
//  src/main.cpp : VR-35, la salle informatique et les postes en panne.
//
//  Jalon 1 : la salle vide aux cotes, la tête et les deux yeux dans le
//  simulateur NKXR, et le temps d'image mesuré.
//
//  Tout ce qui se règle est une donnée, pas une constante du code :
//      data/piece.txt     les cotes de la salle (mesurées au mètre ruban)
//      data/reglages.txt  l'écart interpupillaire, la hauteur des yeux,
//                         l'échelle de rendu, la durée de la mesure
//
//  Le rendu : un compositeur 2D possède l'image de la fenêtre ; chaque oeil a
//  son propre renderer 3D qui dessine hors écran, avec SA caméra (sa pose et
//  sa projection, données par NKXR). Les deux images sont posées côte à côte.
//
//  Commandes du simulateur : souris = tête, ZQSD/WASD = marcher, Échap = quitter.
//  Pour une capture reproductible : SALLE_POSE_FIXE=1 SALLE_CAPTURE=<trame>.
// =============================================================================
#include "NKPlatform/NkPlatformDetect.h"
#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKTime/NkChrono.h"
#include "NKLogger/NkLog.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRHI/Core/NkGraphicsApi.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"

#include "NKXR/NKXR.h"

#include "piece/Piece.h"
#include "mesure/TempsImage.h"

#include <cstdlib> // getenv : nom de la machine et crochets de capture

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

namespace {

	// Les réglages de restitution, lus dans data/reglages.txt (valeurs par défaut
	// si une ligne manque : ce sont des réglages, pas des mesures).
	struct Reglages {
		float32 ipdMm = 63.f;
		float32 hauteurYeux = 1.70f;
		float32 echelleRendu = 1.f;
		float32 echauffement = 120.f;
		float32 echantillon = 600.f;
	};

	Reglages LireReglages(const char *chemin) {
		Reglages r;
		const NkString texte = NkFile::ReadAllText(chemin);
		salle::LireValeur(texte, "ipd_mm", r.ipdMm);
		salle::LireValeur(texte, "hauteur_yeux", r.hauteurYeux);
		salle::LireValeur(texte, "echelle_rendu", r.echelleRendu);
		salle::LireValeur(texte, "mesure_echauffement", r.echauffement);
		salle::LireValeur(texte, "mesure_echantillon", r.echantillon);
		return r;
	}

	// La caméra d'un oeil : sa pose et SA projection (le champ de vision d'un
	// oeil n'est pas symétrique : on le passe tel quel au renderer).
	NkCamera3D CameraDeLOeil(const nkxr::NkXrView &vue) {
		NkCamera3DData cd;
		cd.position = vue.position;
		cd.target = cd.position + nkxr::NkXrForward(vue.orientation);
		cd.up = nkxr::NkXrUp(vue.orientation);
		cd.fovY = (vue.fov.angleUp - vue.fov.angleDown) * 180.f / math::NK_PI_F;
		const float32 tanW = math::NkTan(vue.fov.angleRight) - math::NkTan(vue.fov.angleLeft);
		const float32 tanH = math::NkTan(vue.fov.angleUp) - math::NkTan(vue.fov.angleDown);
		cd.aspect = (tanH > 1e-6f) ? (tanW / tanH) : 1.f;
		cd.nearPlane = 0.05f;
		cd.farPlane = 100.f;
		cd.useFovAsym = true;
		cd.fovLeft = vue.fov.angleLeft;
		cd.fovRight = vue.fov.angleRight;
		cd.fovUp = vue.fov.angleUp;
		cd.fovDown = vue.fov.angleDown;
		return NkCamera3D(cd);
	}

	uint64 EnvU64(const char *nom, uint64 defaut) {
		const char *t = getenv(nom);
		return (t == nullptr || *t == '\0') ? defaut : (uint64)strtoull(t, nullptr, 10);
	}

	const char *NomMachine() {
		const char *n = getenv("COMPUTERNAME"); // Windows
		if (n == nullptr || *n == '\0') n = getenv("HOSTNAME");
		return (n != nullptr && *n != '\0') ? n : "inconnue";
	}

} // namespace

int nkmain(const NkEntryState &state) {
	(void)state;

	// ── Les données ──────────────────────────────────────────────────────────
	salle::Cotes cotes;
	if (!salle::Charger("data/piece.txt", cotes)) {
		logger.Error("[Salle] cotes incompletes : remplir data/piece.txt (lancer depuis la racine du depot).");
		return 1;
	}
	const Reglages reglages = LireReglages("data/reglages.txt");
	const uint64 trameCapture = EnvU64("SALLE_CAPTURE", 0);
	const uint64 trameSortie = EnvU64("SALLE_SORTIE", 0);

	// ── La fenêtre ───────────────────────────────────────────────────────────
	NkWindowConfig cfg;
	cfg.title = "VR-35 : la salle informatique (simulateur NKXR)";
	cfg.width = 1280;
	cfg.height = 720;
	cfg.centered = true;
	NkWindow fenetre(cfg);
	if (!fenetre.IsValid()) return 2;

	// ── La session XR d'abord, le périphérique ensuite ───────────────────────
	const math::NkVec3f depart = salle::PositionDeDepart(cotes);
	nkxr::NkXrSessionDesc desc;
	desc.backend = nkxr::NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
	desc.window = &fenetre;
	desc.ipdMeters = reglages.ipdMm / 1000.f;
	desc.renderScale = reglages.echelleRendu;
	desc.halfRate = false;
	desc.simulator.position = { depart.x, reglages.hauteurYeux, depart.z };
	desc.simulator.eyeHeightMeters = reglages.hauteurYeux;
	desc.simulator.yawDegrees = -25.f; // dos à la porte, regard vers le fond (-z), un peu vers les fenêtres
	desc.simulator.poseFixed = EnvU64("SALLE_POSE_FIXE", 0) != 0;
	nkxr::NkXrSession *session = nkxr::NkXrSession::Create(desc);
	if (session == nullptr) return 3;

	NkDeviceInitInfo devInfo{};
	devInfo.surface = fenetre.GetSurfaceDesc();
	devInfo.width = (uint32)fenetre.GetSize().width;
	devInfo.height = (uint32)fenetre.GetSize().height;
	NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInfo);
	if (device == nullptr || !device->IsValid()) return 4;

	const uint32 W = devInfo.width, H = devInfo.height;
	// Simulateur : chaque oeil occupe une demi-fenêtre, à l'échelle de rendu.
	const uint32 oeilL = uint32(float32(W / 2) * reglages.echelleRendu);
	const uint32 oeilH = uint32(float32(H) * reglages.echelleRendu);
	logger.Infof("[Salle] %s, api %s, rendu %ux%u par oeil, ecart interpupillaire %.1f mm\n",
				 session->GetSystemInfo().systemName, NkGraphicsApiName(device->GetApi()), oeilL, oeilH, reglages.ipdMm);

	// ── Le rendu : un compositeur 2D, et un renderer 3D par oeil ─────────────
	NkRendererConfig cfgMain = NkRendererConfig::For2D(device->GetApi(), W, H);
	cfgMain.Enable(NK_SS_OFFSCREEN);
	NkRenderer *rMain = NkRenderer::Create(device, cfgMain);
	if (rMain == nullptr) return 5;

	NkOffscreenTarget *cibles[2] = { nullptr, nullptr };
	NkRenderer *rOeil[2] = { nullptr, nullptr };
	nkxr::NkXrSwapchain *chaines[2] = { nullptr, nullptr };
	for (uint32 e = 0; e < 2; ++e) {
		NkOffscreenDesc od;
		od.width = oeilL;
		od.height = oeilH;
		od.hasDepth = true;
		od.hdr = false;
		od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
		od.readable = true;
		od.readback = true; // pour les captures
		od.name = (e == 0) ? "Salle_OeilGauche" : "Salle_OeilDroit";
		cibles[e] = rMain->CreateOffscreen(od);
		NkRendererConfig cfgOeil = NkRendererConfig::ForGame(device->GetApi(), oeilL, oeilH);
		cfgOeil.Disable(NK_SS_RENDER2D);
		cfgOeil.Disable(NK_SS_TEXT);
		cfgOeil.Disable(NK_SS_OVERLAY);
		cfgOeil.Enable(NK_SS_OFFSCREEN);
		rOeil[e] = NkRenderer::Create(device, cfgOeil);
		if (cibles[e] == nullptr || rOeil[e] == nullptr) return 6;
		// Un renderer par oeil : changer de cible à chaque trame reconstruirait le graphe.
		rOeil[e]->SetRenderSizeOverride(oeilL, oeilH);
		rOeil[e]->SetFinalColorTarget(rMain->GetTextures()->GetRHIHandle(cibles[e]->GetColorResult()));
		rOeil[e]->SetBackgroundColor({ 0.05f, 0.06f, 0.09f, 1.f });
		nkxr::NkXrSwapchainDesc sd;
		sd.width = oeilL;
		sd.height = oeilH;
		sd.imageCount = 1;
		sd.eye = nkxr::NkXrEye(e);
		chaines[e] = session->CreateSwapchain(sd);
	}

	bool tourne = true, enCours = false;
	NkEventSystem &evenements = NkEvents();
	evenements.AddEventCallback<NkWindowCloseEvent>([&](NkWindowCloseEvent *) { tourne = false; });
	evenements.AddEventCallback<NkKeyPressEvent>([&](NkKeyPressEvent *ev) {
		if (ev->GetKey() == NkKey::NK_ESCAPE) session->RequestExit();
	});
	fenetre.ShowMouse(false);
	fenetre.ClipMouseToClient(true);

	mesure::TempsImage tempsImage(uint32(reglages.echauffement), uint32(reglages.echantillon));
	NkChrono chronoTour;

	// ── La boucle ────────────────────────────────────────────────────────────
	nkxr::NkXrSpace stage(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);
	uint64 trame = 0;
	while (tourne && fenetre.IsOpen()) {
		evenements.PollEvents();
		nkxr::NkXrEvent xev;
		while (session->PollEvent(xev)) {
			if (xev.type != nkxr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED) continue;
			if (xev.state == nkxr::NkXrSessionState::NK_XR_STATE_READY) enCours = session->Begin();
			if (xev.state == nkxr::NkXrSessionState::NK_XR_STATE_STOPPING) {
				session->End();
				enCours = false;
			}
			if (xev.state == nkxr::NkXrSessionState::NK_XR_STATE_EXITING) tourne = false;
		}
		if (!tourne || !enCours) {
			NkChrono::SleepMilliseconds(5);
			continue;
		}

		nkxr::NkXrFrameState etat;
		if (!session->WaitFrame(etat)) continue;
		session->BeginFrame();
		++trame;

		// Les poses des deux yeux, prédites pour l'instant d'affichage.
		nkxr::NkXrView vues[2];
		const bool ontVues = session->LocateViews(stage, etat.predictedDisplayTime, vues);

		if (etat.shouldRender && ontVues && rMain->BeginFrame()) {
			NkICommandBuffer *cmd = rMain->GetCmd();
			for (uint32 e = 0; e < 2; ++e) {
				uint32 index = 0;
				chaines[e]->AcquireImage(index);
				NkRenderer *r = rOeil[e];
				NkRender3D *r3d = r->GetRender3D();
				r->FlushGraphRebuilds();
				r3d->ResetFrame();
				if (auto *mc = r->GetMaterialCollection()) mc->Upload();
				NkSceneContext sctx;
				sctx.camera = CameraDeLOeil(vues[e]);
				sctx.time = float32(trame) / 72.f;
				sctx.ambientIntensity = 0.35f;
				NkLightDesc plafonnier;
				plafonnier.type = NkLightType::NK_DIRECTIONAL;
				plafonnier.direction = { -0.25f, -1.f, -0.35f };
				plafonnier.color = { 1.f, 0.97f, 0.92f };
				plafonnier.intensity = 2.5f;
				plafonnier.castShadow = false;
				sctx.lights.PushBack(plafonnier);
				// Une lumière faible renvoyée par le sol, pour que le plafond ne soit pas noir.
				NkLightDesc rebond;
				rebond.type = NkLightType::NK_DIRECTIONAL;
				rebond.direction = { 0.3f, 1.f, 0.25f };
				rebond.color = { 1.f, 0.98f, 0.95f };
				rebond.intensity = 0.8f;
				rebond.castShadow = false;
				sctx.lights.PushBack(rebond);
				r3d->BeginScene(sctx);
				salle::Soumettre(r3d, r->GetMeshSystem(), cotes);
				if (auto *graph = r->GetRenderGraph()) graph->Execute(cmd);
				chaines[e]->ReleaseImage();
			}
			if (auto *r2d = rMain->GetRender2D()) {
				r2d->DrawImage(cibles[0]->GetColorResult(), { 0.f, 0.f, float32(W) * 0.5f, float32(H) });
				r2d->DrawImage(cibles[1]->GetColorResult(), { float32(W) * 0.5f, 0.f, float32(W) * 0.5f, float32(H) });
				r2d->FillRect({ float32(W) * 0.5f - 1.f, 0.f, 2.f, float32(H) }, { 0.f, 0.f, 0.f, 1.f });
			}
			rMain->Present();
			rMain->EndFrame();
		}

		// La fin de trame, toujours, avec les poses du rendu.
		nkxr::NkXrLayerProjection couche;
		couche.space = nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE;
		for (uint32 e = 0; e < 2; ++e) {
			couche.views[e].pose.position = vues[e].position;
			couche.views[e].pose.orientation = vues[e].orientation;
			couche.views[e].fov = vues[e].fov;
			couche.views[e].swapchain = chaines[e];
			couche.views[e].imageIndex = chaines[e]->GetLastReleasedIndex();
		}
		nkxr::NkXrFrameEndInfo fin;
		fin.displayTime = etat.predictedDisplayTime;
		fin.projection = ontVues ? &couche : nullptr;
		session->EndFrame(fin);

		// Le temps d'image : la durée du tour complet qui vient de finir.
		const float32 ms = float32(chronoTour.Reset().ToMilliseconds());
		if (tempsImage.Ajouter(ms)) {
			tempsImage.Ecrire("mesures/temps_image.txt", NomMachine(), NkGraphicsApiName(device->GetApi()), oeilL, oeilH,
							  reglages.ipdMm);
		}

		if (trameCapture != 0 && trame == trameCapture) {
			device->WaitIdle();
			const bool okG = cibles[0]->Capture("mesures/oeil_gauche.png");
			const bool okD = cibles[1]->Capture("mesures/oeil_droit.png");
			logger.Infof("[Salle] capture trame %llu : oeil gauche %s, oeil droit %s\n", (unsigned long long)trame,
						 okG ? "ok" : "echec", okD ? "ok" : "echec");
		}
		if (trameSortie != 0 && trame == trameSortie) session->RequestExit();
	}

	device->WaitIdle();
	for (uint32 e = 0; e < 2; ++e) {
		if (chaines[e] != nullptr) session->DestroySwapchain(chaines[e]);
		NkRenderer::Destroy(rOeil[e]);
		rMain->DestroyOffscreen(cibles[e]);
	}
	nkxr::NkXrSession::Destroy(session);
	NkRenderer::Destroy(rMain);
	NkDeviceFactory::Destroy(device);
	fenetre.Close();
	return 0;
}
