/**
 * @file NkPlanBenchShapeMeasures.inl
 * @brief Le banc 8 de NKPlanBanc (les formes), première partie : la maison inventée aux formes non
 *        rectangulaires et les mesures indépendantes (racine, sinus, aires par bandes, objets de l'OBJ).
 * @note Morceau de banc/main.cpp, inclus DANS son espace de noms anonyme : il ne se compile pas seul.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// ---------------------------------------------------------------------------------------------------------------
	// 8. (23/12, version 3) LES FORMES. Demande de Rodolf : « des formes pas seulement rectangulaires [...] on doit le
	// rendre complet ». Une maison INVENTÉE (rien d'un plan réel) : une tour ronde de trois niveaux, ses deux escaliers
	// tournants (l'un horaire, l'autre trigonométrique), sa porte et ses fenêtres dans le mur courbe, sa coupole ; la
	// maison, son toit à quatre pans et son escalier droit ; un kiosque octogonal, deux colonnes, un mur en arc percé,
	// un garage et son toit à deux pans. Chaque forme est MESURÉE sur l'OBJ relu et sur les feuilles relues, contre les
	// formules de la géométrie calculées ICI (π r², (2/3) π (R³ - r³), demi-portée × tangente de la pente, polygone
	// rentré : A - P d + d² Σ tan(φ/2)...), avec une racine et un sinus propres au banc : aucun code commun avec le
	// module. Les tolérances : 1 % pour ce que le module découpe en 48 segments par tour (il reste 0,3 % sous le
	// cercle), 3 % pour la coupole (48 x 12 cellules), 0,2 % pour ce qui est exact aux arrondis près (polygones,
	// toits).
	// ---------------------------------------------------------------------------------------------------------------
	const char *kShapes =
		"nkplan 3\n"
		"titre \"Maison des formes (inventée)\"\n"
		"etat \"ESQUISSE\"\n"
		"date \"23/12/2026\"\n"
		"terrain largeur 40 profondeur 32 rue 6 nord 0\n"
		"murs ext 0.2 int 0.12\n"
		"ouverts porche loggia terrasse vide galerie\n"
		"batiment maison \"La maison et sa tour\"\n"
		"  niveau rdc \"Rez-de-chaussée\" court \"Rez\" z 0 h 3\n"
		"    piece sejour sejour \"Séjour\" rect 6 8 14 15\n"
		"    piece ch chambre \"Chambre\" rect 14 8 18 12\n"
		"    piece esc escalier \"Escalier\" rect 14 12 18 15 monte +x\n"
		// (FORMES-2) un rangement sous la terrasse de l'étage : ni acrotère (la terrasse le couvre) ni garde-corps
		"    piece rang magasin \"Rangement\" rect 6 15 12 17\n"
		"    porte battant entre sejour dehors mur h pos 8 centre 10 largeur 1 vers sejour charniere min\n"
		"    porte battant entre sejour ch mur v pos 14 centre 10 largeur 0.9 vers ch charniere min\n"
		"    porte battant entre sejour esc mur v pos 14 centre 13.5 largeur 0.9 vers sejour charniere max\n"
		"    porte battant entre sejour rang mur h pos 15 centre 9 largeur 0.9 vers rang charniere min\n"
		"    fenetre sejour mur h pos 8 centre 7.5 largeur 1.6 allege 0.9 hauteur 1.3 vers dehors\n"
		"    fenetre sejour mur v pos 6 centre 11.5 largeur 1.6 allege 0.9 hauteur 1.3 vers dehors\n"
		"    fenetre ch mur v pos 18 centre 10 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n"
		"    forme tour0 salle circ \"Tour\" cercle 22 11.5 2.5\n"
		"    forme vis0 escalier tournant 22 11.5 0.15 1.4 depart 260 tour -360 marches 17\n"
		"    ouverture porte battant sur tour0 angle 270 largeur 0.9 vers dehors nom \"porte de la tour\"\n"
		"    ouverture fenetre sur tour0 angle 0 largeur 0.8 allege 1 hauteur 1.2 vers dehors\n"
		"  niveau r1 \"Étage\" court \"Étage\" z 3 h 2.8\n"
		"    piece bur bureau \"Bureau\" rect 6 8 14 15\n"
		"    piece ch2 chambre \"Chambre 2\" rect 14 8 18 12\n"
		"    piece pal circ \"Palier\" rect 14 12 18 15\n"
		// (FORMES-2) une terrasse à 3 m du sol : un garde-corps sur ses trois bords libres (10 m)
		"    piece ter terrasse \"Terrasse\" rect 6 15 12 17\n"
		"    porte battant entre bur pal mur v pos 14 centre 13.5 largeur 0.9 vers bur charniere min\n"
		"    porte battant entre ch2 pal mur h pos 12 centre 16 largeur 0.9 vers ch2 charniere min\n"
		"    porte coulissante entre bur ter mur h pos 15 centre 9 largeur 1.6 vers ter\n"
		"    fenetre bur mur h pos 8 centre 10 largeur 1.6 allege 0.9 hauteur 1.3 vers dehors\n"
		"    fenetre bur mur v pos 6 centre 11.5 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n"
		"    fenetre ch2 mur v pos 18 centre 10 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n"
		"    forme toit1 toit quatre_pans 6 8 18 15 pente 30 debord 0.4\n"
		"    forme tour1 salle bureau \"Tour, étage\" cercle 22 11.5 2.5\n"
		"    forme vis1 escalier tournant 22 11.5 0.15 1.4 depart 260 tour 300 marches 16\n"
		"    ouverture fenetre sur tour1 angle 0 largeur 0.8 allege 1 hauteur 1.2 vers dehors\n"
		"    ouverture fenetre sur tour1 angle 180 largeur 0.8 allege 1 hauteur 1.2 vers dehors\n"
		"  niveau r2 \"Belvédère\" court \"Belv.\" z 5.8 h 2.8\n"
		"    forme tour2 salle sejour \"Belvédère\" cercle 22 11.5 2.5\n"
		"    forme dome coupole 22 11.5 2.6 ep 0.15\n"
		"    ouverture fenetre sur tour2 angle 45 largeur 1 allege 0.6 hauteur 1.6 vers dehors\n"
		"    ouverture fenetre sur tour2 angle 135 largeur 1 allege 0.6 hauteur 1.6 vers dehors\n"
		"    ouverture fenetre sur tour2 angle 225 largeur 1 allege 0.6 hauteur 1.6 vers dehors\n"
		"    ouverture fenetre sur tour2 angle 315 largeur 1 allege 0.6 hauteur 1.6 vers dehors\n"
		"batiment annexe \"Le kiosque et le garage\"\n"
		"  niveau jar \"Jardin\" court \"Jardin\" z 0 h 3\n"
		"    piece gar garage \"Garage\" rect 28 18 34 22\n"
		// (FORMES-2) un cellier couvert d'une voûte en berceau, une salle sphérique percée
		"    piece cel magasin \"Cellier\" rect 28 24 34 28\n"
		// (FORMES-2) un local technique à toit plat : un acrotère sur ses quatre bords (16 m)
		"    piece loc tech \"Local\" rect 35 18 39 22\n"
		"    porte battant entre gar dehors mur h pos 18 centre 31 largeur 2.4 vers gar charniere min\n"
		"    porte battant entre cel dehors mur h pos 24 centre 31 largeur 0.9 vers cel charniere min\n"
		"    porte battant entre loc dehors mur v pos 35 centre 20 largeur 0.9 vers loc charniere min\n"
		"    forme toitg toit deux_pans 28 18 34 22 pente 35 faitage y debord 0.3\n"
		"    forme voute1 toit voute 28 24 34 28 faitage x debord 0.3\n"
		"    forme bulle salle sejour \"Bulle\" sphere 33 8 3\n"
		"    forme kiosque salle sejour \"Kiosque\" poly 6.5 19 9.5 19 11.5 21 11.5 24 9.5 26 6.5 26 4.5 24 4.5 21\n"
		"    forme c1 colonne 6.5 17.6 0.15\n"
		"    forme c2 colonne 9.5 17.6 0.15\n"
		"    forme exedre mur arc 20 22 4 200 340 ep 0.25\n"
		"    ouverture porte battant sur exedre angle 270 largeur 1 vers dehors\n"
		"    ouverture fenetre sur exedre angle 230 largeur 1.2 allege 0.8 hauteur 1.2 vers dehors\n"
		// (FORMES-2) le kiosque percé : une porte au sud (côté 1), une fenêtre à l'est (côté 3), une sur un pan
		// coupé (côté 4, de 2,83 m)
		"    ouverture porte battant sur kiosque cote 1 centre 1.5 largeur 0.9 vers dehors\n"
		"    ouverture fenetre sur kiosque cote 3 centre 1.5 largeur 1.2 allege 0.9 hauteur 1.2 vers dehors\n"
		"    ouverture fenetre sur kiosque cote 4 centre 1.4142 largeur 0.8 allege 0.9 hauteur 1.2 vers dehors\n"
		"    ouverture porte battant sur bulle angle 270 largeur 0.9 vers dehors\n"
		"    ouverture fenetre sur bulle angle 90 largeur 0.8 allege 0.6 hauteur 0.8 vers dehors\n";

	const double kPiB = 3.14159265358979323846;

	/// La racine carrée du banc (Newton, par au-dessus : la suite décroît jusqu'à la racine).
	double SqrtB(double x) {
		if (x <= 0.0)
			return 0.0;
		double r = x > 1.0 ? x : 1.0;
		for (int i = 0; i < 400; ++i) {
			const double s = 0.5 * (r + x / r);
			if (s >= r)
				break;
			r = s;
		}
		return r;
	}

	/// Le sinus et le cosinus du banc : réduction au quart de tour le plus proche, puis Taylor jusqu'au degré 17.
	void SinCosB(double a, double &s, double &c) {
		const double q = a / (kPiB / 2.0);
		const nk_int64 k = static_cast<nk_int64>(q >= 0.0 ? q + 0.5 : q - 0.5);
		const double x = a - static_cast<double>(k) * (kPiB / 2.0), x2 = x * x;
		double ts = x, tc = 1.0, ps = x, pc = 1.0;
		for (int i = 1; i <= 8; ++i) {
			ps *= -x2 / static_cast<double>((2 * i) * (2 * i + 1));
			pc *= -x2 / static_cast<double>((2 * i - 1) * (2 * i));
			ts += ps;
			tc += pc;
		}
		switch (((k % 4) + 4) % 4) {
			case 0:
				s = ts, c = tc;
				break;
			case 1:
				s = tc, c = -ts;
				break;
			case 2:
				s = -ts, c = -tc;
				break;
			default:
				s = -tc, c = ts;
				break;
		}
	}

	double Meter(nk_int64 units) {
		return static_cast<double>(units) / 10000.0;
	}

	double RadB(nk_int64 tenThousandthsOfDegree) {
		return static_cast<double>(tenThousandthsOfDegree) / 10000.0 * kPiB / 180.0;
	}

	/// (FORMES-4) L'aire couverte par l'UNION de polygones (x, y à la suite), par bandes verticales RÉGULIÈRES de
	/// largeur « pas » lues en leur milieu : aucun croisement calculé (le produit, lui, borne ses tranches aux sommets
	/// et aux croisements). Erreur : de l'ordre de pas² par sommet, sans commune mesure avec un demi-mur oublié.
	double BandsUnionArea(const NkVector<NkVector<double>> &polys, double step) {
		double xa = 1e30, xz = -1e30;
		for (nk_size i = 0; i < polys.Size(); ++i)
			for (nk_size k = 0; k + 1 < polys[i].Size(); k += 2) {
				xa = polys[i][k] < xa ? polys[i][k] : xa;
				xz = polys[i][k] > xz ? polys[i][k] : xz;
			}
		if (xz <= xa)
			return 0.0;
		auto insert = [](NkVector<double> &a, NkVector<double> &b) { // trie a, b suit
			for (nk_size i = 1; i < a.Size(); ++i) {
				const double x = a[i], y = b[i];
				nk_size j = i;
				while (j > 0 && a[j - 1] > x) {
					a[j] = a[j - 1];
					b[j] = b[j - 1];
					--j;
				}
				a[j] = x;
				b[j] = y;
			}
		};
		const nk_int64 count = static_cast<nk_int64>((xz - xa) / step) + 1;
		const double h = (xz - xa) / static_cast<double>(count);
		double area = 0.0;
		NkVector<double> ys, nothing, start, end;
		for (nk_int64 s = 0; s < count; ++s) {
			const double xm = xa + (static_cast<double>(s) + 0.5) * h;
			start.Clear();
			end.Clear();
			for (nk_size i = 0; i < polys.Size(); ++i) {
				const NkVector<double> &p = polys[i];
				const nk_size np = p.Size() / 2;
				ys.Clear();
				nothing.Clear();
				for (nk_size k = 0; k < np; ++k) {
					const double ax = p[2 * k], ay = p[2 * k + 1], bx = p[2 * ((k + 1) % np)],
								 by = p[2 * ((k + 1) % np) + 1];
					if ((ax < xm) != (bx < xm)) {
						ys.PushBack(ay + (xm - ax) * (by - ay) / (bx - ax));
						nothing.PushBack(0.0);
					}
				}
				insert(ys, nothing);
				for (nk_size m = 0; m + 1 < ys.Size(); m += 2) {
					start.PushBack(ys[m]);
					end.PushBack(ys[m + 1]);
				}
			}
			insert(start, end);
			double top = -1e30, length = 0.0;
			for (nk_size i = 0; i < start.Size(); ++i) {
				const double a = start[i] > top ? start[i] : top; // la part de [deb, fin] pas encore couverte
				if (end[i] > a)
					length += end[i] - a;
				top = end[i] > top ? end[i] : top;
			}
			area += length * h;
		}
		return area;
	}

	bool Near(double measure, double expected, double tolRel) {
		const double gap = measure - expected, bound = tolRel * (expected < 0.0 ? -expected : expected);
		return gap <= bound && -gap <= bound;
	}

	/// Un réel en texte, « n » décimales (pour les phrases du banc).
	NkString Dec(double v, int n) {
		double f = 1.0;
		for (int i = 0; i < n; ++i)
			f *= 10.0;
		const double w = v * f;
		const nk_int64 e = static_cast<nk_int64>(w >= 0.0 ? w + 0.5 : w - 0.5);
		const nk_int64 a = e < 0 ? -e : e, p = static_cast<nk_int64>(f);
		NkString s = e < 0 ? NkString("-") : NkString();
		s += Integer(a / p);
		if (n > 0) {
			NkString fr = Integer(a % p);
			while (fr.Length() < static_cast<nk_size>(n))
				fr = NkString("0") + fr;
			s += NkString(",") + fr;
		}
		return s;
	}

	/// Les mesures d'un objet de l'OBJ relu (en mètres) : son volume (flux de la hauteur), l'aire vue de dessus des
	/// faces tournées vers le haut et leur aire vraie (les pentes), l'aire des faces verticales, ses hauteurs extrêmes
	/// (demi-unités) et le centre de ses sommets (plan, mètres).
	struct NkObjMeasure {
			bool present = false;
			double volume = 0.0, topArea = 0.0, trueTopArea = 0.0, verticalArea = 0.0, cx = 0.0, cy = 0.0;
			nk_int64 zMin = 0, zMax = 0;
			/// (FORMES-2) le centre de gravité du VOLUME (plan, mètres) : les faces entre deux cellules s'y annulent,
			/// il ne dépend pas du découpage (la moyenne des sommets, si : un méridien de plus d'un côté la fait
			/// pencher)
			double gx = 0.0, gy = 0.0;
	};

	nk_int32 NamedObject(const NkReadObj &o, const NkString &name) {
		for (nk_size i = 0; i < o.names.Size(); ++i)
			if (o.names[i] == name)
				return static_cast<nk_int32>(i);
		return -1;
	}

	NkObjMeasure Measure(const NkReadObj &o, const NkString &name) {
		NkObjMeasure r;
		const nk_int32 ob = NamedObject(o, name);
		if (ob < 0)
			return r;
		const double d = 1.0 / 20000.0; // une demi-unité, en mètres
		double sx = 0.0, sy = 0.0;
		nk_int64 nv = 0;
		nk_int64 ref[3] = {0, 0, 0};
		double gv = 0.0, gxs = 0.0, gzs = 0.0; // (FORMES-2) 6 × le volume, et ses moments en x et en z de l'OBJ
		for (nk_size t = 0; t < o.objectFace.Size(); ++t) {
			if (o.objectFace[t] != ob)
				continue;
			const nk_int64 *p0 = &o.v[static_cast<nk_size>(o.f[3 * t]) * 3],
						   *p1 = &o.v[static_cast<nk_size>(o.f[3 * t + 1]) * 3],
						   *p2 = &o.v[static_cast<nk_size>(o.f[3 * t + 2]) * 3];
			const nk_int64 ax = p1[0] - p0[0], ay = p1[1] - p0[1], az = p1[2] - p0[2], bx = p2[0] - p0[0],
						   by = p2[1] - p0[1], bz = p2[2] - p0[2];
			const nk_int64 nx = ay * bz - az * by, ny = az * bx - ax * bz,
						   nz = ax * by - ay * bx; // axes de l'OBJ : Y monte
			const double fx = static_cast<double>(nx), fy = static_cast<double>(ny), fz = static_cast<double>(nz);
			const double area = SqrtB(fx * fx + fy * fy + fz * fz) / 2.0 * d * d;
			r.volume += static_cast<double>(p0[1] + p1[1] + p2[1]) * fy / 6.0 * d * d * d;
			if (ny > 0) {
				r.topArea += fy / 2.0 * d * d;
				r.trueTopArea += area;
			} else if (ny == 0)
				r.verticalArea += area;
			const nk_int64 *p[3] = {p0, p1, p2};
			// (FORMES-2) le centre de gravité du volume : chaque triangle et un point de référence (le premier sommet
			// lu) forment un tétraèdre de volume signé, dont le centre pèse ce volume
			if (!r.present)
				ref[0] = p0[0], ref[1] = p0[1], ref[2] = p0[2];
			{
				double q[3][3];
				for (int k = 0; k < 3; ++k)
					for (int c = 0; c < 3; ++c)
						q[k][c] = static_cast<double>(p[k][c] - ref[c]);
				const double v6 = q[0][0] * (q[1][1] * q[2][2] - q[1][2] * q[2][1]) -
								  q[0][1] * (q[1][0] * q[2][2] - q[1][2] * q[2][0]) +
								  q[0][2] * (q[1][0] * q[2][1] - q[1][1] * q[2][0]);
				gv += v6;
				gxs += v6 * (q[0][0] + q[1][0] + q[2][0]) / 4.0;
				gzs += v6 * (q[0][2] + q[1][2] + q[2][2]) / 4.0;
			}
			for (int k = 0; k < 3; ++k) {
				if (!r.present || p[k][1] < r.zMin)
					r.zMin = p[k][1];
				if (!r.present || p[k][1] > r.zMax)
					r.zMax = p[k][1];
				r.present = true;
				sx += static_cast<double>(p[k][0]) * d;
				sy -= static_cast<double>(p[k][2]) * d; // OBJ : z = -y du plan
				++nv;
			}
		}
		if (nv > 0)
			r.cx = sx / static_cast<double>(nv), r.cy = sy / static_cast<double>(nv);
		if (gv != 0.0) {
			r.gx = (static_cast<double>(ref[0]) + gxs / gv) * d;
			r.gy = -(static_cast<double>(ref[2]) + gzs / gv) * d; // OBJ : z = -y du plan
		}
		return r;
	}

	/// Le centre (plan, mètres) des faces d'un objet tournées vers le haut et posées à la hauteur « z » (demi-unités),
	/// pondéré par l'aire : le dessus d'une marche.
	bool TopCenter(const NkReadObj &o, const NkString &name, nk_int64 z, double &x, double &y) {
		const nk_int32 ob = NamedObject(o, name);
		double s = 0.0, sx = 0.0, sy = 0.0;
		for (nk_size t = 0; ob >= 0 && t < o.objectFace.Size(); ++t) {
			if (o.objectFace[t] != ob)
				continue;
			const nk_int64 *p0 = &o.v[static_cast<nk_size>(o.f[3 * t]) * 3],
						   *p1 = &o.v[static_cast<nk_size>(o.f[3 * t + 1]) * 3],
						   *p2 = &o.v[static_cast<nk_size>(o.f[3 * t + 2]) * 3];
			if (p0[1] != z || p1[1] != z || p2[1] != z)
				continue;
			const nk_int64 ax = p1[0] - p0[0], az = p1[2] - p0[2], bx = p2[0] - p0[0], bz = p2[2] - p0[2];
			const double a = static_cast<double>(az * bx - ax * bz); // deux fois l'aire, positive vers le haut
			if (a <= 0.0)
				continue;
			s += a;
			sx += a * static_cast<double>(p0[0] + p1[0] + p2[0]) / 3.0;
			sy -= a * static_cast<double>(p0[2] + p1[2] + p2[2]) / 3.0;
		}
		if (s <= 0.0)
			return false;
		x = sx / s / 20000.0, y = sy / s / 20000.0;
		return true;
	}

	/// (FORMES-2) L'étendue en plan (mètres) des sommets d'un objet posés à la hauteur « z » (demi-unités) : le
	/// faîtage.
	bool ExtentA(const NkReadObj &o, const NkString &name, nk_int64 z, double &x0, double &x1, double &y0, double &y1) {
		const nk_int32 ob = NamedObject(o, name);
		bool seen = false;
		x0 = x1 = y0 = y1 = 0.0;
		for (nk_size t = 0; ob >= 0 && t < o.objectFace.Size(); ++t) {
			if (o.objectFace[t] != ob)
				continue;
			for (nk_size k = 0; k < 3; ++k) {
				const nk_int64 *p = &o.v[static_cast<nk_size>(o.f[3 * t + k]) * 3];
				if (p[1] != z)
					continue;
				const double x = static_cast<double>(p[0]) / 20000.0, y = -static_cast<double>(p[2]) / 20000.0;
				if (!seen || x < x0)
					x0 = x;
				if (!seen || x > x1)
					x1 = x;
				if (!seen || y < y0)
					y0 = y;
				if (!seen || y > y1)
					y1 = y;
				seen = true;
			}
		}
		return seen;
	}

	/// Le nombre de hauteurs distinctes des sommets d'un objet (une marche : son dessous et son dessus).
	nk_size DistinctHeights(const NkReadObj &o, const NkString &name) {
		const nk_int32 ob = NamedObject(o, name);
		NkVector<nk_uint64> z;
		for (nk_size t = 0; ob >= 0 && t < o.objectFace.Size(); ++t)
			if (o.objectFace[t] == ob)
				for (nk_size k = 0; k < 3; ++k)
					z.PushBack(static_cast<nk_uint64>(o.v[static_cast<nk_size>(o.f[3 * t + k]) * 3 + 1] +
													  (static_cast<nk_int64>(1) << 40)));
		SortU64(z);
		nk_size n = 0;
		for (nk_size i = 0; i < z.Size(); ++i)
			if (i == 0 || z[i] != z[i - 1])
				++n;
		return n;
	}

	/// La direction (x, y) est-elle celle de l'angle « a » (radians), à « tolDeg » degrés près ?
	bool InDirection(double x, double y, double a, double tolDeg) {
		double s, c, st, ct;
		SinCosB(a, s, c);
		SinCosB(tolDeg * kPiB / 180.0, st, ct);
		const double n = SqrtB(x * x + y * y);
		if (n <= 0.0)
			return false;
		const double cross = (x * s - y * c) / n, point = (x * c + y * s) / n;
		return point > 0.0 && cross <= st && -cross <= st;
	}

	/// Les points « x,y x,y ... » d'un polygone de feuille (mm) : les valeurs, dans l'ordre.
	bool PointsOf(const NkString &pts, NkVector<double> &xy) {
		const char *c = pts.CStr();
		while (*c) {
			while (*c == ' ' || *c == ',')
				++c;
			if (!*c)
				break;
			char buffer[40];
			nk_size n = 0;
			while (*c && *c != ' ' && *c != ',' && n + 1 < 40)
				buffer[n++] = *c++;
			buffer[n] = 0;
			nk_int64 v = 0;
			if (!NkPlanParseNumber(buffer, v))
				return false;
			xy.PushBack(static_cast<double>(v) / 10000.0);
		}
		return xy.Size() >= 6 && xy.Size() % 2 == 0;
	}

	/// L'aire (mm² de feuille) d'un polygone, par la formule du lacet ; -1 s'il est illisible.
	double AreaMm2(const NkString &pts) {
		NkVector<double> xy;
		if (!PointsOf(pts, xy))
			return -1.0;
		const nk_size k = xy.Size() / 2;
		double s = 0.0;
		for (nk_size i = 0; i < k; ++i) {
			const nk_size j = (i + 1) % k;
			s += xy[2 * i] * xy[2 * j + 1] - xy[2 * j] * xy[2 * i + 1];
		}
		return s < 0.0 ? -s / 2.0 : s / 2.0;
	}

	/// Le polygone rentré de « d » mètres d'un polygone convexe (sommets en unités, sens quelconque) : son aire et son
	/// périmètre, par les formules A - P d + d² Σ tan(φ/2) et P - 2 d Σ tan(φ/2) (φ : l'angle extérieur à chaque
	/// sommet).
	void InsetPolygon(const NkVector<NkPlanPoint> &pts, double d, double &area, double &perimeter, double &areaAxis,
					  double &perimeterAxis) {
		const nk_size n = pts.Size();
		double A = 0.0, P = 0.0, T = 0.0;
		for (nk_size i = 0; i < n; ++i) {
			const NkPlanPoint &a = pts[(i + n - 1) % n], &b = pts[i], &c = pts[(i + 1) % n];
			A += Meter(b.x) * Meter(c.y) - Meter(c.x) * Meter(b.y);
			const double ux = Meter(b.x - a.x), uy = Meter(b.y - a.y), vx = Meter(c.x - b.x), vy = Meter(c.y - b.y);
			const double read = SqrtB(ux * ux + uy * uy), lv = SqrtB(vx * vx + vy * vy);
			P += lv;
			const double sinPhi = (ux * vy - uy * vx) / (read * lv), cosPhi = (ux * vx + uy * vy) / (read * lv);
			T += (sinPhi < 0.0 ? -sinPhi : sinPhi) / (1.0 + cosPhi);
		}
		areaAxis = A < 0.0 ? -A / 2.0 : A / 2.0;
		perimeterAxis = P;
		area = areaAxis - P * d + d * d * T;
		perimeter = P - 2.0 * d * T;
	}

	/// La demi-épaisseur (mètres) du mur d'une forme : la sienne, sinon celle des murs extérieurs.
	double HalfThickness(const NkPlanDocument &doc, const NkPlanShape &f) {
		return Meter(f.thickness > 0 ? f.thickness : doc.exteriorWall) / 2.0;
	}

	/// (FORMES-4) La surface nette d'une salle (m²), recalculée par le banc : un cercle, le 48-gone de rayon r - d
	/// (sommets sur le cercle) ; un polygone, ses côtés rentrés de d (sommet + d (n1 + n2) / (1 + n1.n2), n : les
	/// normales intérieures), puis le lacet. -1 pour une forme qui n'est pas une salle.
	double HallSurfaceBench(const NkPlanDocument &doc, const NkPlanShape &f) {
		const double dE = HalfThickness(doc, f);
		double s, c;
		SinCosB(2.0 * kPiB / static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN), s, c);
		if (f.kind == NkPlanShapeKind::NK_PlanShapeKind_Round_Hall) {
			const double rho = Meter(f.r) - dE;
			return static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN) / 2.0 * rho * rho * s;
		}
		if (f.kind != NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall || f.points.Size() < 3)
			return -1.0;
		const nk_size np = f.points.Size();
		double A = 0.0;
		for (nk_size k = 0; k < np; ++k)
			A += Meter(f.points[k].x) * Meter(f.points[(k + 1) % np].y) -
				 Meter(f.points[(k + 1) % np].x) * Meter(f.points[k].y);
		const double sg = A > 0.0 ? 1.0 : -1.0; // sens trigonométrique : la normale intérieure est (-ey, ex)
		NkVector<double> x, y;
		for (nk_size k = 0; k < np; ++k) {
			const NkPlanPoint &pa = f.points[(k + np - 1) % np], &pb = f.points[k], &pc = f.points[(k + 1) % np];
			const double e1x = Meter(pb.x - pa.x), e1y = Meter(pb.y - pa.y), e2x = Meter(pc.x - pb.x),
						 e2y = Meter(pc.y - pb.y);
			const double l1 = SqrtB(e1x * e1x + e1y * e1y), l2 = SqrtB(e2x * e2x + e2y * e2y);
			const double n1x = -sg * e1y / l1, n1y = sg * e1x / l1, n2x = -sg * e2y / l2, n2y = sg * e2x / l2;
			const double kk = dE / (1.0 + n1x * n2x + n1y * n2y);
			x.PushBack(Meter(pb.x) + kk * (n1x + n2x));
			y.PushBack(Meter(pb.y) + kk * (n1y + n2y));
		}
		double a = 0.0;
		for (nk_size k = 0; k < np; ++k)
			a += x[k] * y[(k + 1) % np] - x[(k + 1) % np] * y[k];
		return a < 0.0 ? -a / 2.0 : a / 2.0;
	}

	/// Le début d'une page de la feuille (« data-niveau » d'un plan, « data-facades » ou « data-coupes ») et sa fin.
	bool Page(const NkString &h, const NkString &key, nk_size &start, nk_size &end, double &scale) {
		start = Find(h, key.CStr(), 0);
		end = start;
		scale = 0.0;
		if (start >= h.Length())
			return false;
		end = Find(h, "</svg>", start);
		scale = static_cast<double>(ReadInteger(AttributeOf(h, start, "data-echelle")));
		return scale > 0.0;
	}

