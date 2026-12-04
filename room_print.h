// v39: impressora 3D. Incluído em room.c logo depois de room_final.h (usa decos, stock, dc, toy, say e o dinheiro/avisos da oficina).
// Pequeno = 5 a 6 min, grande = 6 a 7 min (tempo corre só com o quarto aberto). Pronto: A na impressora pega o objeto e já entra no modo de colocar.
#define PRINT_PATH "game:/xplayer_impressora.dat"

static const char *const pr_name[6] = { "Robô", "Foguete", "Vaso espiral", "Torre Eiffel", "Gatinho", "Engrenagem" };
static const int pr_secs[6] = { 336, 324, 312, 360, 348, 300 }; // pequeno; o grande leva 60 s a mais (6 a 7 min)

static void print_save(void)
{
	FILE *const f = fopen(PRINT_PATH, "w");
	if (!f)
		return;
	fprintf(f, "%d %d %d %d %d %d %d", pr.given, pr.model, pr.big, pr.total, pr.left, pr.busy, pr.done);
	fclose(f);
}

static void print_load(void) // depois de store_load: a primeira impressora vem de presente
{
	memset(&pr, 0, sizeof pr);
	FILE *const f = fopen(PRINT_PATH, "r");
	if (f) {
		int g = 0, m = 0, b = 0, t = 0, l = 0, bu = 0, d = 0;
		if (fscanf(f, "%d %d %d %d %d %d %d", &g, &m, &b, &t, &l, &bu, &d) == 7 && m >= 0 && m < 6 && t > 0 && t < 60 * 60 * 20 && l >= 0 && l <= t) {
			pr.given = g != 0;
			pr.model = m;
			pr.big = b != 0;
			pr.total = t;
			pr.left = l;
			pr.busy = bu != 0 && !d;
			pr.done = d != 0;
		}
		fclose(f);
	}
	if (!pr.given) {
		int id = 0;
		while (id < NDC && dcat[id].shape != DS_PRINTER)
			id++;
		if (id < NDC && stock[id] < 1 && placed_n(id) < 1) {
			stock[id] = 1;
			store_save();
		}
		pr.given = true;
		print_save();
	}
}

static void print_tick(void) // 60 vezes por segundo
{
	if (!pr.busy)
		return;
	if (--pr.left <= 0) {
		pr.busy = false;
		pr.done = true;
		pr.left = 0;
		sfx_play(SFX_PHONE);
		shop_say("Impressão pronta! Aperte A na impressora.");
		print_save();
	} else if (pr.left % 900 == 0) {
		print_save();
	}
}

static bool print_ready(void) { return pr.done; }
static void print_open(void) { pr.menu = true; pr.confirm = false; if (pr.busy) pr.sel = pr.model; }

// Pega o objeto pronto e já abre o Decorar no modo colocar (chão, mesa ou onde a mira achar encaixe).
static void print_collect(void)
{
	const int id = pr_id(pr.model, pr.big);
	if (stock[id] >= 20) {
		shop_say("Você já tem muitos desse objeto.");
		return;
	}
	stock[id]++;
	pr.done = false;
	pr.menu = false;
	print_save();
	store_save();
	dc.active = true;
	dc.mode = DM_PLACE;
	dc.cat = dcat[id].cat;
	dc.cur = id;
	dc.sel = 0;
	while (cat_id(dc.cat, dc.sel) != id && dc.sel < 64)
		dc.sel++;
	dc.moving = false;
	dc.confirm = false;
	dc.rot = 0.0f;
	rm.editing = true;
	say("A coloca   LB RB gira   B inventário");
	sfx_play(SFX_PICK);
}

// true enquanto o menu da impressora continua aberto.
static bool print_update(const RoomPad *p)
{
	if (p->up || p->down)
		pr.sel = (pr.sel + (p->down ? 1 : 5)) % 6, pr.confirm = false;
	if (p->left || p->right)
		pr.big = !pr.big;
	if (p->y && pr.busy) {
		if (!pr.confirm) {
			pr.confirm = true;
			shop_say("Y de novo cancela a impressão");
		} else {
			pr.busy = false;
			pr.confirm = false;
			print_save();
			shop_say("Impressão cancelada");
			return false;
		}
	}
	if (p->a && !pr.busy) {
		pr.model = pr.sel;
		pr.total = pr.left = (pr_secs[pr.sel] + (pr.big ? 60 : 0)) * 60;
		pr.busy = true;
		pr.done = false;
		pr.menu = false;
		print_save();
		sfx_play(SFX_DROP);
		shop_say("Imprimindo... volte em alguns minutos");
		return false;
	}
	return true;
}

static void print_draw(float w, float h)
{
	const float pw = 600, ph = 372, x = (w - pw) * 0.5f, y = (h - ph) * 0.5f;
	char s[96];
	ui_rect(0, 0, w, h, 0xB0000000);
	ui_rect(x - 2, y - 2, pw + 4, ph + 4, 0xFFFF7A18);
	ui_gradient(x, y, pw, ph, 0xFF24262A, 0xFF0C0C0E);
	ui_gradient(x, y, pw, 46, 0x50FFFFFF, 0x00FFFFFF);
	ui_text_center(w * 0.5f, y + 22, 2, 0xFFFF9A40, "IMPRESSORA 3D");
	for (int i = 0; i < 6; i++) {
		const float ry = y + 60 + (float)i * 36;
		const bool on = i == pr.sel;
		if (on)
			ui_rect(x + 14, ry, pw - 28, 32, 0xFF3A2410);
		ui_rect(x + 22, ry + 6, 20, 20, dcat[pr_id(i, 0)].a);
		ui_text(x + 56, ry + 8, 2, on ? 0xFFFFFFFF : 0xFFB8BCC4, pr_name[i]);
		const int sec = pr_secs[i] + (pr.big ? 60 : 0);
		snprintf(s, sizeof s, "%d:%02d", sec / 60, sec % 60);
		ui_text(x + pw - 100, ry + 8, 2, on ? 0xFFFFD090 : 0xFF8A8F98, s);
	}
	snprintf(s, sizeof s, "Tamanho:  < %s >", pr.big ? "Grande (chão)" : "Pequeno (mesa ou chão)");
	ui_text_center(w * 0.5f, y + 284, 2, 0xFFE8FFD0, s);
	if (pr.busy) {
		const float prog = 1.0f - (float)pr.left / (float)pr.total, bx = x + 30, bw = pw - 60;
		const int sec = pr.left / 60;
		ui_rect(bx, y + 316, bw, 14, 0xFF101114);
		ui_rect(bx, y + 316, bw * prog, 14, 0xFFFF7A18);
		snprintf(s, sizeof s, "Imprimindo %s: %d%%   faltam %d:%02d   Y cancelar   B fechar", pr_name[pr.model], (int)(prog * 100.0f), sec / 60, sec % 60);
		ui_text_center(w * 0.5f, y + 342, 1, 0xFFD1D1D1, s);
	} else {
		ui_text_center(w * 0.5f, y + 330, 1, 0xFFD1D1D1, "Cima/Baixo escolhe   Esq/Dir tamanho   A imprimir   B fechar");
	}
}
