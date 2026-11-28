// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/src/NKCharacterStudio/NkCsVisage.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Le visage parametrique (voir NkCsVisage.h).
// -----------------------------------------------------------------------------
#include "NKCharacterStudio/NkCsVisage.h"
#include "NKCharacterStudio/NkCsLissage.h"
#include "NKCharacterStudio/NkCsYeux.h"
#include "NKCharacterStudio/Sources/NkSourceMakeHuman.h"

#include "NKAvatar/NkAvatarZonesParam.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkSortie.h"
#include "NKFileSystem/NkFile.h"
#include "NKGeometry/NkGeoNkchar.h"
#include "NKGeometry/NkGeoParametres.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace studio {

		namespace {

			bool Lire(const char *chemin, NkString &out) {
				NkFile f(chemin, NkFileMode::NK_READ_BINARY);
				if (!f.IsOpen())
					return false;
				out = f.ReadAll();
				f.Close();
				return true;
			}

			bool Ecrire(const char *chemin, const NkString &t) {
				NkFile f(chemin, NkFileMode::NK_WRITE_BINARY);
				if (!f.IsOpen())
					return false;
				f.Write(t.Data(), t.Length());
				f.Close();
				return true;
			}

			bool Egal(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			bool LirePersonnage(const char *chemin, geometry::NkGeoPersonnage &p, char *pq, uint32 cap) {
				NkString t;
				if (!Lire(chemin, t)) {
					NkSnprintf(pq, cap, "%s : illisible", chemin);
					return false;
				}
				return geometry::NkGeoLireNkchar(t.Data(), t.Length(), p, pq, cap);
			}

			/// (25/11, nkcharacter-visage-2) la subdivision PAR-DESSUS la cage, si le .nkchar la demande : la cage
			/// `sortie` reste ecrite telle quelle ; la surface lissee va dans `sortie`.lisse.obj (et les yeux, s'ils
			/// existent, `sortie`.yeux.obj -> `sortie`.yeux.lisse.obj). `r` : le code de la source (rien si elle a echoue).
			int32 Lisser(const geometry::NkGeoPersonnage &p, const char *sortie, int32 r) {
				if (r != 0 || p.subdivision == 0u)
					return r;
				NkString ch(sortie);
				ch.Append(".lisse.obj");
				if (NkCsSubdiviser(sortie, ch.CStr(), p.subdivision) != 0)
					return 2;
				NkString yeux(sortie);
				yeux.Append(".yeux.obj");
				NkFile f(yeux.CStr(), NkFileMode::NK_READ_BINARY);
				if (!f.IsOpen())
					return 0;
				f.Close();
				NkString yl(sortie);
				yl.Append(".yeux.lisse.obj");
				return NkCsSubdiviser(yeux.CStr(), yl.CStr(), p.subdivision) != 0 ? 2 : 0;
			}

		} // namespace

		int32 NkCsVisage(const char *fnkchar, const char *sortie) {
			char pq[512] = {0};
			geometry::NkGeoPersonnage p;
			if (!LirePersonnage(fnkchar, p, pq, sizeof(pq))) {
				NkPrintfSortie("[visage] ECHEC : %s\n", pq);
				return 2;
			}
			NkString td;
			geometry::NkGeoDefinitions d;
			if (!Lire(p.definitions, td) || !geometry::NkGeoLireDefinitions(td.Data(), td.Length(), d, pq, sizeof(pq))) {
				NkPrintfSortie("[visage] ECHEC : definitions %s : %s\n", p.definitions, pq[0] ? pq : "illisibles");
				return 2;
			}
			// chaque valeur doit nommer un parametre (une faute de frappe ne passe pas en silence)
			for (usize i = 0; i < p.valeurs.Size(); ++i)
				if (geometry::NkGeoIndiceParametre(d, p.valeurs[i].id) < 0) {
					NkPrintfSortie("[visage] ECHEC : parametre inconnu : %s\n", p.valeurs[i].id);
					return 2;
				}
			NkVector<float32> v;
			for (usize i = 0; i < d.params.Size(); ++i)
				v.PushBack(geometry::NkGeoValeurDe(p, d.params[i].id, d.params[i].defaut));
			const char *couper = env::GetEnvVar("NK_CS_COUPER");
			if (couper && !couper[0])
				couper = nullptr;
			NkVector<geometry::NkGeoCommande> cmd;
			uint32 ramenees = 0u;
			geometry::NkGeoEvaluer(d, v.Data(), p.source, cmd, ramenees, couper);
			NkPrintfSortie("[visage] %s : source %c, %u parametres definis (version %u), %u valeurs, %u commandes, %u "
						   "ramenees%s%s\n",
						   fnkchar, p.source, (unsigned)d.params.Size(), (unsigned)d.version, (unsigned)p.valeurs.Size(),
						   (unsigned)cmd.Size(), (unsigned)ramenees, couper ? " ; COUPE : " : "", couper ? couper : "");
			char l[400];
			NkString texte;
			if (p.source == 'B') {
				// les reglages de MakeHuman : une macro repart de son neutre ; un modificateur part de 0
				const float32 neutre[avatar::kNkAvMhMacros] = {25.f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f,
															   0.5f, 0.5f, 1.f / 3.f, 1.f / 3.f, 1.f / 3.f};
				float32 macro[avatar::kNkAvMhMacros];
				for (uint32 k = 0; k < avatar::kNkAvMhMacros; ++k)
					macro[k] = neutre[k];
				texte.Append("# NKCharacter Studio : reglages MakeHuman tires du .nkchar (ecrits pour la trace)\nlimite 4\n");
				// (25/11, nkcharacter-visage-4) `globe_borne <b>` : la ligne du .nkchar (gardee par NKGeometry comme ligne
				// inconnue) elargit la borne du globe qui grandit avec la paupiere (NkAvMhPersonnage::globeBorne)
				for (usize i = 0; i < p.inconnues.Size(); ++i) {
					const char *li = p.inconnues[i].CStr();
					const char *mot = "globe_borne ";
					usize k = 0;
					while (mot[k] && li[k] == mot[k])
						++k;
					if (mot[k])
						continue;
					texte.Append(li);
					texte.Append("\n");
				}
				for (usize c = 0; c < cmd.Size(); ++c) {
					bool estMacro = false;
					for (uint32 k = 0; k < avatar::kNkAvMhMacros; ++k)
						if (Egal(cmd[c].cible, avatar::NkAvMhNomMacro(k))) {
							macro[k] += cmd[c].v[0];
							estMacro = true;
						}
					if (!estMacro) {
						NkSnprintf(l, sizeof(l), "cible %s %.9g\n", cmd[c].cible, (double)cmd[c].v[0]);
						texte.Append(l);
					}
				}
				for (uint32 k = 0; k < avatar::kNkAvMhMacros; ++k) {
					NkSnprintf(l, sizeof(l), "%s %.9g\n", avatar::NkAvMhNomMacro(k), (double)macro[k]);
					texte.Append(l);
				}
				NkString ch(sortie);
				ch.Append(".nkmh");
				if (!Ecrire(ch.CStr(), texte)) {
					NkPrintfSortie("[visage] ECHEC : %s non ecrit\n", ch.CStr());
					return 2;
				}
				return Lisser(p, sortie, avatar::NkAvBancMh(p.base, ch.CStr(), sortie));
			}
			if (p.source == 'A') {
				// une pile d'operations de zone ; les plages de chaque operateur employe sont elargies (le stylise va
				// au-dela des plages par defaut, rien n'est fige)
				texte.Append("# NKCharacter Studio : pile de zones tiree du .nkchar (ecrite pour la trace)\n");
				for (usize c = 0; c < cmd.Size(); ++c) {
					char zone[96], op[96];
					usize i = 0;
					while (cmd[c].cible[i] && cmd[c].cible[i] != ':' && i + 1u < sizeof(zone)) {
						zone[i] = cmd[c].cible[i];
						++i;
					}
					zone[i] = 0;
					if (cmd[c].cible[i] != ':') {
						NkPrintfSortie("[visage] ECHEC : cible A sans « zone:operateur » : %s\n", cmd[c].cible);
						return 2;
					}
					NkSnprintf(op, sizeof(op), "%s", cmd[c].cible + i + 1u);
					NkSnprintf(l, sizeof(l), "limite * %s -6 6\n", op);
					texte.Append(l);
					if (cmd[c].nv == 1u)
						NkSnprintf(l, sizeof(l), "op %s %s %.9g\n", zone, op, (double)cmd[c].v[0]);
					else
						NkSnprintf(l, sizeof(l), "op %s %s %.9g %.9g %.9g\n", zone, op, (double)cmd[c].v[0],
								   (double)cmd[c].v[1], (double)cmd[c].v[2]);
					texte.Append(l);
				}
				NkString ch(sortie);
				ch.Append(".pile.nkpile");
				if (!Ecrire(ch.CStr(), texte)) {
					NkPrintfSortie("[visage] ECHEC : %s non ecrit\n", ch.CStr());
					return 2;
				}
				// (25/11, nkcharacter-visage-3) les yeux de la base suivent les paupieres, et les paupieres le globe
				// (NkCsYeux.h) : la source A deplacait la peau sans le globe (paupieres tirees loin de l'oeil)
				int32 r = avatar::NkAvBancZonesParam(p.base, p.zones, ch.CStr(), sortie);
				if (r == 0)
					r = NkCsYeuxSuivent(p.base, sortie);
				return Lisser(p, sortie, r);
			}
			NkPrintfSortie("[visage] ECHEC : source %c non disponible (A : nos zones ; B : MakeHuman)\n", p.source);
			return 2;
		}

		int32 NkCsAllerRetour(const char *fnkchar, const char *copie) {
			char pq[512] = {0};
			geometry::NkGeoPersonnage a, b;
			if (!LirePersonnage(fnkchar, a, pq, sizeof(pq))) {
				NkPrintfSortie("[nkchar] ECHEC : %s\n", pq);
				return 2;
			}
			NkString t;
			geometry::NkGeoEcrireNkchar(a, t);
			if (!Ecrire(copie, t) || !LirePersonnage(copie, b, pq, sizeof(pq))) {
				NkPrintfSortie("[nkchar] ECHEC : la copie %s : %s\n", copie, pq);
				return 2;
			}
			NkString t2;
			geometry::NkGeoEcrireNkchar(b, t2);
			bool ok = a.version == b.version && a.source == b.source && Egal(a.definitions, b.definitions) &&
					  Egal(a.base, b.base) && Egal(a.zones, b.zones) && Egal(a.style, b.style) &&
					  a.valeurs.Size() == b.valeurs.Size() && a.inconnues.Size() == b.inconnues.Size() &&
					  t.Length() == t2.Length() && Egal(t.CStr(), t2.CStr());
			uint32 bits = 0u;
			for (usize i = 0; ok && i < a.valeurs.Size(); ++i) {
				union {
						float32 f;
						uint32 u;
				} x, y;
				x.f = a.valeurs[i].v;
				y.f = b.valeurs[i].v;
				ok = Egal(a.valeurs[i].id, b.valeurs[i].id) && x.u == y.u;
				bits += ok ? 1u : 0u;
			}
			NkPrintfSortie("[nkchar] aller-retour %s -> %s : %u valeurs identiques au bit, %u lignes inconnues gardees : %s\n",
						   fnkchar, copie, (unsigned)bits, (unsigned)a.inconnues.Size(), ok ? "VERT" : "ROUGE");
			return ok ? 0 : 1;
		}

	} // namespace studio
} // namespace nkentseu
