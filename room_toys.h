// Brinquedos do quarto (v11/v12): arminha com alvos, óculos VR e lixeira que apaga itens. Incluído em room.c antes de room_update().
enum { TOY_NONE, TOY_GUN, TOY_VR, TOY_TRASH, TOY_SWITCH, TOY_PRINT };
#include "elyndra.h"
#include "switch_hub.h"

// Item do acervo na mira (o mais perto). targets: procura alvos de pé; senão, arminha, óculos ou lixeira.
static int toy_ray(bool targets, float reach)
{
	const float dx = sinf(rm.yaw) * cosf(rm.pitch), dy = sinf(rm.pitch), dz = cosf(rm.yaw) * cosf(rm.pitch);
	int best = -1;
	for (int i = 0; i < MAXD; i++) {
		if (!decos[i].used)
			continue;
		const DCat *const k = &dcat[decos[i].id];
		if (targets ? !is_target(k->shape) || down[i] : k->shape != DS_GUN && k->shape != DS_VR && k->shape != DS_TRASH && k->shape != DS_SWITCH && k->shape != DS_ARCADE && k->shape != DS_JUKE && k->shape != DS_PRINTER)
			continue;
		const float cy = decos[i].y + (k->shape == DS_TARGET ? 0.0f : k->shape == DS_STAND ? k->h - k->w * 0.5f : k->h * 0.5f);
		const float ox = decos[i].x - rm.x, oy = cy - EYE, oz = decos[i].z - rm.z;
		const float t = ox * dx + oy * dy + oz * dz, r = k->w * 0.5f + 0.03f;
		if (t > 0.1f && t < reach && ox * ox + oy * oy + oz * oz - t * t < r * r)
			best = i, reach = t;
	}
	return best;
}

// true: o quadro é do brinquedo (VR). Com a arminha devolve false e o jogador continua andando.
static bool toy_update(const RoomPad *p)
{
	for (int i = 0; i < MAXD; i++)
		if (down[i])
			down[i]--;
	if (toy.shot)
		toy.shot--;
	if (toy.mode == TOY_SWITCH && p->menu && mg.scr != SW_HUB) { // B nos jogos volta ao menu do Switch
		mg.scr = SW_HUB;
		eb_music(-1);
		sfx_music(-1);
		sfx_play(SFX_DROP);
		return true;
	}
	if (toy.mode != TOY_NONE && p->menu) {
		if (toy.mode == TOY_SWITCH) {
			eb_music(-1);
			sfx_music(-1);
		}
		toy.mode = TOY_NONE;
		sfx_play(SFX_DROP);
		return true;
	}
	if (toy.mode == TOY_PRINT) { // menu da impressora 3D (room_print.h)
		if (!print_update(p))
			toy.mode = TOY_NONE;
		return true;
	}
	if (toy.mode == TOY_SWITCH) {
		mg_update(p);
		return true;
	}
	if (toy.mode == TOY_TRASH) {
		int i = deco_aim();
		if (i == toy.bin) // a lixeira em uso não se apaga
			i = -1;
		toy.aim = i;
		if (p->a && i >= 0) {
			const Deco old = decos[i];
			decos[i] = (Deco){ 0 };
			down[i] = 0;
			push((DAct){ .kind = A_DEL, .slot = i, .a = old }); // já salva
			toy.deleted++;
			toy.aim = -1;
			sfx_play(SFX_DROP);
		} else if (p->y && toy.deleted > 0) {
			undo();
			toy.deleted--;
			sfx_play(SFX_PICK);
		}
		return false;
	}
	if (toy.mode == TOY_VR) {
		if (p->a)
			toy.scene = (toy.scene + 1) % 3, sfx_play(SFX_PICK);
		RoomPad look = *p;
		look.look = 0.0f; // no VR os gatilhos não inclinam
		player_look(&look, 1.0f);
		return true;
	}
	if (toy.mode == TOY_GUN && p->a && !toy.shot) {
		toy.shot = 12;
		sfx_play(SFX_PICK);
		const int hit = toy_ray(true, 8.0f);
		if (hit >= 0) {
			down[hit] = 180;
			toy.score++;
			sfx_play(SFX_DROP);
		}
	}
	return false;
}

static void toy_vr_draw(float w, float h)
{
	static const char *const name[3] = { "PRAIA", "ESPAÇO", "CIDADE À NOITE" };
	static const uint32_t sky[3] = { 0xFF6EC6F0, 0xFF05061A, 0xFF18123A }, ground[3] = { 0xFFE8D090, 0xFF05061A, 0xFF101014 };
	const int s = toy.scene;
	const float pan = rm.yaw / (2.0f * PI_F); // girar a cabeça desliza a paisagem
	ui_rect(0, 0, w, h, sky[s]);
	ui_rect(0, h * 0.62f, w, h * 0.38f, ground[s]);
	if (s == 0)
		ui_rect(0, h * 0.52f, w, h * 0.10f, 0xFF1E78C0);
	for (int i = 0; i < 40; i++) {
		float u = (float)((i * 37) % 40) / 40.0f - pan;
		u -= floorf(u);
		const float x = u * w, v = (float)((i * 17) % 23) / 23.0f;
		if (s == 1)
			ui_rect(x, v * h, 3, 3, 0xFFFFFFFF);
		else if (s == 2 && i < 20) {
			const float top = h * (0.30f + 0.25f * v);
			ui_rect(x, top, w * 0.05f, h * 0.62f - top, 0xFF08080E);
			ui_rect(x + 10, top + 12, 8, 8, 0xFFFFD860);
			ui_rect(x + 30, top + 40, 8, 8, 0xFFFFD860);
		} else if (s == 0 && i < 6) { // coqueiros
			ui_rect(x, h * 0.50f, 10, h * 0.25f, 0xFF6A4020);
			ui_rect(x - 40, h * 0.48f, 90, 16, 0xFF2C8A30);
			ui_rect(x - 22, h * 0.45f, 54, 14, 0xFF3AA83A);
		}
	}
	ui_rect(0, 0, w, h * 0.09f, 0xFF000000); // moldura dos óculos
	ui_rect(0, h * 0.91f, w, h * 0.09f, 0xFF000000);
	ui_rect(0, 0, w * 0.06f, h, 0xFF000000);
	ui_rect(w * 0.94f, 0, w * 0.06f, h, 0xFF000000);
	ui_text_center(w * 0.5f, h * 0.03f, 2, 0xFFFFFFFF, name[s]);
	ui_text_center(w * 0.5f, h * 0.94f, 1, 0xFFD1D1D1, "Girar: olhar   A trocar de lugar   B tirar os óculos");
}

static void toy_draw(float w, float h)
{
	if (toy.mode == TOY_PRINT) {
		print_draw(w, h);
	} else if (toy.mode == TOY_SWITCH) {
		mg_draw(w, h);
	} else if (toy.mode == TOY_TRASH) {
		char s[96];
		ui_rect(w * 0.5f - 10, h * 0.5f - 1, 20, 3, 0xFFFF6050);
		ui_rect(w * 0.5f - 1, h * 0.5f - 10, 3, 20, 0xFFFF6050);
		ui_rect(w * 0.5f - 300, h * 0.72f, 600, 66, 0xD0000000);
		if (toy.aim >= 0 && decos[toy.aim].used)
			snprintf(s, sizeof s, "A  Apagar: %s", dcat[decos[toy.aim].id].name);
		else
			snprintf(s, sizeof s, "Aponte para um item do inventário");
		ui_text_center(w * 0.5f, h * 0.72f + 10, 1, 0xFFFFB0A0, s);
		snprintf(s, sizeof s, "Apagados: %d     Y desfazer     B fechar a lixeira", toy.deleted);
		ui_text_center(w * 0.5f, h * 0.72f + 40, 1, 0xFFD1D1D1, s);
	} else if (toy.mode == TOY_VR) {
		toy_vr_draw(w, h);
	} else if (toy.mode == TOY_GUN) {
		const float kick = (float)toy.shot * 2.0f, x = w * 0.66f, y = h * 0.76f + kick;
		ui_rect(x, y, w * 0.13f, h * 0.09f, 0xFFFF7A18);
		ui_rect(x - w * 0.04f, y + h * 0.015f, w * 0.04f, h * 0.045f, 0xFF2E86D8);
		ui_rect(x + w * 0.08f, y + h * 0.09f, w * 0.04f, h * 0.14f, 0xFF2E86D8);
		ui_rect(w * 0.5f - 12, h * 0.5f - 1, 24, 3, 0xFFFFFFFF);
		ui_rect(w * 0.5f - 1, h * 0.5f - 12, 3, 24, 0xFFFFFFFF);
		if (toy.shot > 6)
			ui_rect(w * 0.5f - 5, h * 0.5f - 5, 10, 10, 0xFFFFD020);
		char s[80];
		snprintf(s, sizeof s, "Acertos: %d     A atirar   B guardar", toy.score);
		ui_text_center(w * 0.5f, h * 0.06f, 2, 0xFFE8FFD0, s);
	} else if (toy.aim >= 0 && decos[toy.aim].used && dv.dev == DEV_NONE && !rm.paused && !rm.seq) {
		ui_rect(w * 0.5f - 220, h * 0.67f, 440, 36, 0xC0000000);
		ui_text_center(w * 0.5f, h * 0.67f + 12, 1, 0xFFE8FFD0, dcat[decos[toy.aim].id].shape == DS_PRINTER ? (print_ready() ? "A  Pegar o objeto e colocar" : "A  Usar a impressora 3D") : dcat[decos[toy.aim].id].shape == DS_GUN ? "A  Pegar a arminha" : dcat[decos[toy.aim].id].shape == DS_VR ? "A  Colocar os óculos VR" : dcat[decos[toy.aim].id].shape == DS_SWITCH ? "A  Jogar no Switch" : dcat[decos[toy.aim].id].shape == DS_ARCADE ? "A  Jogar no fliperama" : dcat[decos[toy.aim].id].shape == DS_JUKE ? "A  Tocar música sorteada" : "A  Usar a lixeira");
	}
}
