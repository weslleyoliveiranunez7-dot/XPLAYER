// v36 (versão final): loja do PC, rotina do bichinho (gato ou cachorro), formatos de guitarra e vinis raros.
// Incluído em room.c logo depois de room_deco.h. O dinheiro é o da oficina (shop.c).
#define LOJA_PATH "game:/xplayer_loja.dat"

enum { ST_RATION, ST_DOG, ST_GSHAPE0, ST_DISC0 = ST_GSHAPE0 + 4, ST_DECOR0 = ST_DISC0 + 5 };
static const char *const gshape_name[5] = { "clássica", "redonda", "serra", "flecha", "estrela" };
static const int gshape_price[5] = { 0, 400, 500, 600, 800 };
static const char *const rskin_name[6] = { "preto", "azul", "dourado", "rosa", "verde neon", "arco-íris" };
static const int rskin_price[6] = { 0, 500, 900, 500, 600, 1200 };
static int gown = 1, rown = 1; // bits dos formatos / vinis que o jogador tem (bit 0 = o de sempre)
static bool dog_owned;
static int deco_ids[256], deco_n;

static int deco_price(int id)
{
	const DCat *const k = &dcat[id];
	int p;
	if (k->cat == DC_WALL)
		p = 30 + (int)(k->w * k->h * 220.0f);
	else if (k->cat == DC_TABLE)
		p = 40 + (int)(k->w * k->d * k->h * 4000.0f);
	else
		p = 80 + (int)(k->w * k->d * k->h * 600.0f);
	return (p > 1500 ? 1500 : p) / 10 * 10;
}

static void guitar_save(void)
{
	FILE *const f = fopen("game:/xplayer_guitarra.dat", "w");
	if (f) {
		fprintf(f, "%d %d", gskin, gshape);
		fclose(f);
	}
}

static void store_save(void)
{
	FILE *const f = fopen(LOJA_PATH, "w");
	if (!f)
		return;
	fprintf(f, "LOJA1 %d %d %d %d %d %d %d\n", ration, dog_owned, pet_kind, gown, rown, gshape, rskin);
	for (int i = 0; i < NDC; i++)
		fprintf(f, "%d ", stock[i]);
	fclose(f);
}

static void store_load(void)
{
	deco_n = 0;
	for (int i = 0; i < NDC && deco_n < 256; i++)
		if (!is_target(dcat[i].shape) && !is_printed(dcat[i].shape))
			deco_ids[deco_n++] = i;
	memset(stock, 0, sizeof stock);
	gown = rown = 1;
	ration = pet_kind = gshape = rskin = 0;
	dog_owned = false;
	FILE *const f = fopen(LOJA_PATH, "r");
	int dog = 0, kind = 0;
	if (f) {
		if (fscanf(f, "LOJA1 %d %d %d %d %d %d %d", &ration, &dog, &kind, &gown, &rown, &gshape, &rskin) == 7) {
			for (int i = 0; i < NDC; i++) {
				int n = 0;
				if (fscanf(f, "%d", &n) != 1)
					break;
				stock[i] = (uint8_t)(n < 0 ? 0 : n > 99 ? 99 : n);
			}
		}
		fclose(f);
	}
	dog_owned = dog != 0;
	pet_kind = dog_owned && kind ? 1 : 0;
	gown |= 1, rown |= 1;
	if (gshape < 0 || gshape > 4 || !(gown >> gshape & 1))
		gshape = 0;
	if (rskin < 0 || rskin > 5 || !(rown >> rskin & 1))
		rskin = 0;
	if (ration < 0 || ration > 99)
		ration = 0;
	for (int i = 0; i < NDC; i++) { // o que já está no quarto continua valendo
		const int n = placed_n(i);
		if (!is_target(dcat[i].shape) && stock[i] < n)
			stock[i] = (uint8_t)n;
	}
	{ // formato da guitarra: o arquivo antigo só tinha a cor
		FILE *const g = fopen("game:/xplayer_guitarra.dat", "r");
		int c = 0, s = 0;
		if (g) {
			const int got = fscanf(g, "%d %d", &c, &s);
			if (got >= 1 && c >= 0 && c <= 4)
				gskin = c;
			if (got == 2 && s >= 0 && s <= 4 && (gown >> s & 1))
				gshape = s;
			fclose(g);
		}
	}
}

int store_count(void) { return ST_DECOR0 + deco_n; }

void store_info(int i, char *name, int n, int *price, char *state, int sn)
{
	state[0] = 0;
	*price = 0;
	if (i == ST_RATION) {
		snprintf(name, (size_t)n, "Ração (5 refeições)");
		*price = 40;
		snprintf(state, (size_t)sn, "tem %d", ration);
	} else if (i == ST_DOG) {
		snprintf(name, (size_t)n, "Cachorro (adotar / trocar)");
		*price = dog_owned ? 0 : 300;
		snprintf(state, (size_t)sn, "%s", !dog_owned ? "" : pet_kind ? "em casa: cachorro" : "em casa: gato");
	} else if (i < ST_DISC0) {
		const int k = i - ST_GSHAPE0 + 1;
		snprintf(name, (size_t)n, "Guitarra: %s", gshape_name[k]);
		*price = gown >> k & 1 ? 0 : gshape_price[k];
		snprintf(state, (size_t)sn, "%s", gshape == k ? "em uso" : gown >> k & 1 ? "tem" : "");
	} else if (i < ST_DECOR0) {
		const int k = i - ST_DISC0 + 1;
		snprintf(name, (size_t)n, "Vinil raro: %s", rskin_name[k]);
		*price = rown >> k & 1 ? 0 : rskin_price[k];
		snprintf(state, (size_t)sn, "%s", rskin == k ? "em uso" : rown >> k & 1 ? "tem" : "");
	} else {
		const int id = deco_ids[i - ST_DECOR0];
		snprintf(name, (size_t)n, "%s", dcat[id].name);
		*price = deco_price(id);
		snprintf(state, (size_t)sn, "tem %d", stock[id]);
	}
}

bool store_buy(int i)
{
	if (i < 0 || i >= store_count())
		return false;
	if (i == ST_RATION) {
		if (ration > 90 || !shop_spend(40))
			return false;
		ration += 5;
		shop_say("Ração comprada! Coloque na tigela.");
	} else if (i == ST_DOG) {
		if (!dog_owned) {
			if (!shop_spend(300))
				return false;
			dog_owned = true;
			pet_kind = 1;
			shop_say("Cachorro adotado!");
		} else {
			pet_kind = !pet_kind;
			shop_say(pet_kind ? "O cachorro chegou." : "O gato voltou.");
		}
		pet_state = 0;
		pet_gone = false;
		pet_out_wait = 2400;
	} else if (i < ST_DISC0) {
		const int k = i - ST_GSHAPE0 + 1;
		if (!(gown >> k & 1)) {
			if (!shop_spend(gshape_price[k]))
				return false;
			gown |= 1 << k;
		}
		gshape = k;
		guitar_save();
		shop_say("Formato novo na guitarra!");
	} else if (i < ST_DECOR0) {
		const int k = i - ST_DISC0 + 1;
		if (!(rown >> k & 1)) {
			if (!shop_spend(rskin_price[k]))
				return false;
			rown |= 1 << k;
		}
		rskin = k;
		shop_say("Vinil raro na vitrola! Esq/Dir troca.");
	} else {
		const int id = deco_ids[i - ST_DECOR0];
		if (stock[id] >= 20) {
			shop_say("Você já tem muitos desse.");
			return false;
		}
		if (!shop_spend(deco_price(id)))
			return false;
		stock[id]++;
		shop_say("Comprado! Está no Decorar > Inventário.");
	}
	sfx_play(SFX_PHONE);
	store_save();
	return true;
}

// ---- Bichinho: ração, tigela, passeio, xixi e cocô ----
enum { PS_WALK, PS_TO_BOWL, PS_EAT, PS_TO_SPOT, PS_SQUAT, PS_TO_DOOR, PS_LEAVE, PS_OUT, PS_COME };
#define DOOR_X (-RX + 0.1f) // v37: dentro do vão da porta (parede oeste)
#define DOOR_Z ((DOOR_ZA + DOOR_ZB) * 0.5f)
#define DOOR_OUT_X (-RX - 0.35f) // já no anexo, fora de vista
static bool pet_poop, pet_beg;

static int mess_count(void)
{
	int n = 0;
	for (int i = 0; i < 3; i++)
		n += mess[i].used;
	return n;
}

static int mess_nearest(void)
{
	int best = -1;
	float bd = 1e9f;
	for (int i = 0; i < 3; i++) {
		const float d = (mess[i].x - rm.x) * (mess[i].x - rm.x) + (mess[i].z - rm.z) * (mess[i].z - rm.z);
		if (mess[i].used && d < bd)
			bd = d, best = i;
	}
	return best;
}

static bool pet_step(float speed)
{
	const float dx = cat_tx - cat_x, dz = cat_tz - cat_z, d = sqrtf(dx * dx + dz * dz);
	if (d <= 0.02f)
		return true;
	cat_x += dx / d * speed, cat_z += dz / d * speed;
	if (fabsf(dx) > 0.002f)
		pet_face = dx > 0 ? 1 : -1;
	return false;
}

static void pet_reset(void)
{
	pet_state = PS_WALK;
	pet_hunger = pet_dip = pet_timer = bowl_food = 0;
	pet_wait = 1200;
	pet_poop = pet_beg = false;
	pet_gone = false;
	pet_out_wait = 2400 + (int)(hash01(rm.frame + 17u) * 3600.0f);
	memset(mess, 0, sizeof mess);
}

static void pet_update(void)
{
	pet_dip = 0;
	pet_hunger++;
	if (pet_wait > 0)
		pet_wait--;
	if (pet_out_wait > 0)
		pet_out_wait--;
	if (pet_t > 0) { // carinho
		pet_t--;
		return;
	}
	const float spd = pet_kind ? 0.006f : 0.004f;
	switch (pet_state) {
	case PS_TO_DOOR: // v37: vai até a porta
		if (pet_step(spd)) {
			pet_state = PS_LEAVE;
			cat_tx = DOOR_OUT_X, cat_tz = DOOR_Z;
		}
		break;
	case PS_LEAVE: // atravessa a porta e some
		if (pet_step(spd)) {
			pet_gone = true;
			pet_state = PS_OUT;
			// às vezes volta logo (10 a 25 s), às vezes demora (1 a 3 min)
			pet_timer = hash01(rm.frame + 23u) < 0.5f ? 600 + (int)(hash01(rm.frame + 29u) * 900.0f) : 3600 + (int)(hash01(rm.frame + 31u) * 7200.0f);
			shop_say(pet_kind ? "O cachorro saiu de casa..." : "O gato saiu de casa...");
		}
		break;
	case PS_OUT: // fora de casa: não aparece
		if (--pet_timer <= 0) {
			pet_gone = false;
			cat_x = DOOR_OUT_X, cat_z = DOOR_Z;
			cat_tx = DOOR_X + 0.5f, cat_tz = DOOR_Z;
			pet_state = PS_COME;
			shop_say(pet_kind ? "O cachorro voltou! Au au!" : "O gato voltou! Miau!");
		}
		break;
	case PS_COME: // entra pela porta
		if (pet_step(spd)) {
			pet_state = PS_WALK;
			pet_out_wait = 3000 + (int)(hash01(rm.frame + 37u) * 5400.0f);
			cat_tx = cat_x, cat_tz = cat_z;
		}
		break;
	case PS_TO_BOWL:
		if (pet_step(spd)) {
			pet_face = 1;
			if (bowl_food > 0) {
				pet_state = PS_EAT;
				pet_timer = 480;
				pet_beg = false;
			} else if (!pet_beg) {
				pet_beg = true;
				shop_say(pet_kind ? "O cachorro está com fome! Ração na tigela." : "O gato está com fome! Ração na tigela.");
			}
		}
		break;
	case PS_EAT:
		pet_dip = 1;
		if (bowl_food > 0)
			bowl_food--;
		if (--pet_timer <= 0) {
			pet_hunger = 0;
			pet_state = PS_WALK;
			pet_poop = true;
			pet_wait = 1500 + (int)(hash01(rm.frame) * 1500.0f);
			bowl_food = 0;
		}
		break;
	case PS_TO_SPOT:
		if (pet_step(spd)) {
			pet_state = PS_SQUAT;
			pet_timer = 150;
		}
		break;
	case PS_SQUAT:
		pet_dip = 2;
		if (--pet_timer <= 0) {
			for (int i = 0; i < 3; i++)
				if (!mess[i].used) {
					mess[i].used = true;
					mess[i].x = cat_x - 0.12f * (float)pet_face;
					mess[i].z = cat_z;
					mess[i].kind = hash01(rm.frame + 7u) < 0.55f ? 0 : 1;
					shop_say(mess[i].kind ? "Fez cocô! Olhe para baixo e aperte A." : "Fez xixi! Olhe para baixo e aperte A.");
					break;
				}
			pet_poop = false;
			pet_state = PS_WALK;
		}
		break;
	default: // PS_WALK: passeia pelo quarto
		if (pet_step(spd) && rm.frame % 240u == 0u) {
			cat_tx = -0.7f + 1.4f * hash01(rm.frame);
			cat_tz = -0.7f + 0.9f * hash01(rm.frame + 5u);
		}
		if (pet_hunger > 1800 && bowl_food > 0) {
			pet_state = PS_TO_BOWL;
		} else if (pet_hunger > 5400 && bowl_food == 0) {
			pet_state = PS_TO_BOWL;
		} else if (pet_poop && pet_wait == 0) {
			if (mess_count() >= 3) {
				pet_poop = false;
			} else {
				pet_state = PS_TO_SPOT;
				cat_tx = -0.6f + 1.3f * hash01(rm.frame + 11u);
				cat_tz = -0.8f + 1.0f * hash01(rm.frame + 13u);
			}
		}
		if (pet_state == PS_WALK && !pet_poop && pet_out_wait == 0 && pet_hunger < 1500 && mess_count() < 3) {
			pet_state = PS_TO_DOOR; // v37: quer dar uma voltinha na rua (gato e cachorro)
			cat_tx = DOOR_X, cat_tz = DOOR_Z;
		}
		if (pet_state == PS_TO_BOWL)
			cat_tx = BOWL_X - 0.24f, cat_tz = BOWL_Z + 0.02f;
		break;
	}
}

// A olhando para a tigela: põe ração (gasta 1 refeição)
static void pet_bowl_use(void)
{
	if (bowl_food > 0) {
		shop_say("A tigela ainda tem ração.");
	} else if (ration <= 0) {
		shop_say("Sem ração! Compre no PC (aba Loja).");
	} else {
		ration--;
		bowl_food = 480;
		pet_beg = false;
		shop_say("Ração colocada!");
		sfx_play(SFX_DROP);
		store_save();
	}
}

static void mess_clean(void)
{
	const int i = mess_nearest();
	if (i < 0)
		return;
	mess[i].used = false;
	shop_say("Limpinho!");
	sfx_play(SFX_PICK);
}
