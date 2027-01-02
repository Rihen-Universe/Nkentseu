// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsVisage.cpp
 * @brief Le visage parametrique (voir NkCsVisage.h).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCharacterStudio/NkCsVisage.h"
#include "NKCharacterStudio/NkCsLissage.h"
#include "NKCharacterStudio/NkCsYeux.h"
#include "NKCharacterStudio/Sources/NkSourceMakeHuman.h"

#include "NKAvatar/NkAvatarZonesParam.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkFile.h"
#include "NKGeometry/NkGeoNkchar.h"
#include "NKGeometry/NkGeoParameters.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace studio {

		namespace {

			bool Lire(const char *chemin, NkString &out) {
				NkFile f(chemin, NkFileMode::NK_FileMode_Read_Binary);
				if (!f.IsOpen())
					return false;
				out = f.ReadAll();
				f.Close();
				return true;
			}

			bool Ecrire(const char *chemin, const NkString &t) {
				NkFile f(chemin, NkFileMode::NK_FileMode_Write_Binary);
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

			bool LirePersonnage(const char *chemin, geometry::NkGeoCharacter &p, char *pq, uint32 cap) {
				NkString t;
				if (!Lire(chemin, t)) {
					NkSnprintf(pq, cap, "%s : illisible", chemin);
					return false;
				}
				return geometry::NkGeoReadNkchar(t.Data(), t.Length(), p, pq, cap);
			}

			/// (25/11, nkcharacter-visage-2) la subdivision PAR-DESSUS la cage, si le .nkchar la demande : la cage
			/// `sortie` reste ecrite telle quelle ; la surface lissee va dans `sortie`.lisse.obj (et les yeux, s'ils
			/// existent, `sortie`.yeux.obj -> `sortie`.yeux.lisse.obj). `r` : le code de la source (rien si elle a
			/// echoue).
			int32 Lisser(const geometry::NkGeoCharacter &p, const char *sortie, int32 r) {
				if (r != 0 || p.subdivision == 0u)
					return r;
				NkString ch(sortie);
				ch.Append(".lisse.obj");
				if (NkCsSubdiviser(sortie, ch.CStr(), p.subdivision) != 0)
					return 2;
				NkString yeux(sortie);
				yeux.Append(".yeux.obj");
				NkFile f(yeux.CStr(), NkFileMode::NK_FileMode_Read_Binary);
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
			geometry::NkGeoCharacter p;
			if (!LirePersonnage(fnkchar, p, pq, sizeof(pq))) {
				NkPrintfOutput("[visage] ECHEC : %s\n", pq);
				return 2;
			}
			NkString td;
			geometry::NkGeoDefinitions d;
			if (!Lire(p.definitions, td) ||
				!geometry::NkGeoReadDefinitions(td.Data(), td.Length(), d, pq, sizeof(pq))) {
				NkPrintfOutput("[visage] ECHEC : definitions %s : %s\n", p.definitions, pq[0] ? pq : "illisibles");
				return 2;
			}
			// chaque valeur doit nommer un parametre (une faute de frappe ne passe pas en silence)
			for (usize i = 0; i < p.values.Size(); ++i)
				if (geometry::NkGeoParameterIndex(d, p.values[i].id) < 0) {
					NkPrintfOutput("[visage] ECHEC : parametre inconnu : %s\n", p.values[i].id);
					return 2;
				}
			NkVector<float32> v;
			for (usize i = 0; i < d.params.Size(); ++i)
				v.PushBack(geometry::NkGeoValueOf(p, d.params[i].id, d.params[i].defaultValue));
			const char *couper = env::GetEnvVar("NK_CS_COUPER");
			if (couper && !couper[0])
				couper = nullptr;
			NkVector<geometry::NkGeoCommand> cmd;
			uint32 ramenees = 0u;
			geometry::NkGeoEvaluate(d, v.Data(), p.source, cmd, ramenees, couper);
			NkPrintfOutput("[visage] %s : source %c, %u parametres definis (version %u), %u valeurs, %u commandes, %u "
						   "ramenees%s%s\n",
						   fnkchar, p.source, (unsigned)d.params.Size(), (unsigned)d.version, (unsigned)p.values.Size(),
						   (unsigned)cmd.Size(), (unsigned)ramenees, couper ? " ; COUPE : " : "", couper ? couper : "");
			char l[400];
			NkString texte;
			if (p.source == 'B') {
				// les reglages de MakeHuman : une macro repart de son neutre ; un modificateur part de 0
				const float32 neutre[avatar::kNkAvMhMacros] = {25.f, 0.5f, 0.5f,	  0.5f,		 0.5f,	   0.5f,
															   0.5f, 0.5f, 1.f / 3.f, 1.f / 3.f, 1.f / 3.f};
				float32 macro[avatar::kNkAvMhMacros];
				for (uint32 k = 0; k < avatar::kNkAvMhMacros; ++k)
					macro[k] = neutre[k];
				texte.Append(
					"# NKCharacter Studio : reglages MakeHuman tires du .nkchar (ecrits pour la trace)\nlimite 4\n");
				// (25/11, nkcharacter-visage-4) `globe_borne <b>` : la ligne du .nkchar (gardee par NKGeometry comme
				// ligne inconnue) elargit la borne du globe qui grandit avec la paupiere (NkAvMhPersonnage::globeBorne)
				for (usize i = 0; i < p.unknownLines.Size(); ++i) {
					const char *li = p.unknownLines[i].CStr();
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
						if (Egal(cmd[c].target, avatar::NkAvMhNomMacro(k))) {
							macro[k] += cmd[c].v[0];
							estMacro = true;
						}
					if (!estMacro) {
						NkSnprintf(l, sizeof(l), "cible %s %.9g\n", cmd[c].target, (double)cmd[c].v[0]);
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
					NkPrintfOutput("[visage] ECHEC : %s non ecrit\n", ch.CStr());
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
					while (cmd[c].target[i] && cmd[c].target[i] != ':' && i + 1u < sizeof(zone)) {
						zone[i] = cmd[c].target[i];
						++i;
					}
					zone[i] = 0;
					if (cmd[c].target[i] != ':') {
						NkPrintfOutput("[visage] ECHEC : cible A sans « zone:operateur » : %s\n", cmd[c].target);
						return 2;
					}
					NkSnprintf(op, sizeof(op), "%s", cmd[c].target + i + 1u);
					NkSnprintf(l, sizeof(l), "limite * %s -6 6\n", op);
					texte.Append(l);
					if (cmd[c].valueCount == 1u)
						NkSnprintf(l, sizeof(l), "op %s %s %.9g\n", zone, op, (double)cmd[c].v[0]);
					else
						NkSnprintf(l, sizeof(l), "op %s %s %.9g %.9g %.9g\n", zone, op, (double)cmd[c].v[0],
								   (double)cmd[c].v[1], (double)cmd[c].v[2]);
					texte.Append(l);
				}
				NkString ch(sortie);
				ch.Append(".pile.nkpile");
				if (!Ecrire(ch.CStr(), texte)) {
					NkPrintfOutput("[visage] ECHEC : %s non ecrit\n", ch.CStr());
					return 2;
				}
				// (25/11, nkcharacter-visage-3) les yeux de la base suivent les paupieres, et les paupieres le globe
				// (NkCsYeux.h) : la source A deplacait la peau sans le globe (paupieres tirees loin de l'oeil)
				int32 r = avatar::NkAvBenchZonesParam(p.base, p.zones, ch.CStr(), sortie);
				if (r == 0)
					r = NkCsYeuxSuivent(p.base, sortie);
				return Lisser(p, sortie, r);
			}
			NkPrintfOutput("[visage] ECHEC : source %c non disponible (A : nos zones ; B : MakeHuman)\n", p.source);
			return 2;
		}

		int32 NkCsAllerRetour(const char *fnkchar, const char *copie) {
			char pq[512] = {0};
			geometry::NkGeoCharacter a, b;
			if (!LirePersonnage(fnkchar, a, pq, sizeof(pq))) {
				NkPrintfOutput("[nkchar] ECHEC : %s\n", pq);
				return 2;
			}
			NkString t;
			geometry::NkGeoWriteNkchar(a, t);
			if (!Ecrire(copie, t) || !LirePersonnage(copie, b, pq, sizeof(pq))) {
				NkPrintfOutput("[nkchar] ECHEC : la copie %s : %s\n", copie, pq);
				return 2;
			}
			NkString t2;
			geometry::NkGeoWriteNkchar(b, t2);
			bool ok = a.version == b.version && a.source == b.source && Egal(a.definitions, b.definitions) &&
					  Egal(a.base, b.base) && Egal(a.zones, b.zones) && Egal(a.style, b.style) &&
					  a.values.Size() == b.values.Size() && a.unknownLines.Size() == b.unknownLines.Size() &&
					  t.Length() == t2.Length() && Egal(t.CStr(), t2.CStr());
			uint32 bits = 0u;
			for (usize i = 0; ok && i < a.values.Size(); ++i) {
				union {
						float32 f;
						uint32 u;
				} x, y;

				x.f = a.values[i].v;
				y.f = b.values[i].v;
				ok = Egal(a.values[i].id, b.values[i].id) && x.u == y.u;
				bits += ok ? 1u : 0u;
			}
			NkPrintfOutput(
				"[nkchar] aller-retour %s -> %s : %u valeurs identiques au bit, %u lignes inconnues gardees : %s\n",
				fnkchar, copie, (unsigned)bits, (unsigned)a.unknownLines.Size(), ok ? "VERT" : "ROUGE");
			return ok ? 0 : 1;
		}

	} // namespace studio
} // namespace nkentseu
