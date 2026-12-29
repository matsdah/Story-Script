#include "StoryView.h"
#include "TextLayout.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ── Layout, in canvas units ─────────────────────────────────────────── */

#define CANVAS_WIDTH 1280.0f
#define CANVAS_HEIGHT 720.0f
#define COLUMN_X 200.0f
#define COLUMN_WIDTH 880.0f

#define NAME_SIZE 42.0f
#define TEXT_SIZE 38.0f
#define LINE_HEIGHT 46.0f
#define HINT_SIZE 27.0f
#define TITLE_SIZE 104.0f
#define TITLE_LINE_HEIGHT 100.0f

#define NAME_Y 474.0f
#define TEXT_Y 526.0f
#define LINES_PER_PAGE 3

#define CHOICE_TEXT_X (COLUMN_X + 56.0f)
#define CHOICE_TEXT_WIDTH (COLUMN_WIDTH - 56.0f)
#define CHOICE_PADDING 7.0f
#define CHOICES_BOTTOM 676.0f

#define SPRITE_HEIGHT 640.0f

/* ── Timing, in seconds ──────────────────────────────────────────────── */

#define CHARACTERS_PER_SECOND 55.0f
#define BACKGROUND_FADE 0.8f
#define SPRITE_FADE 0.35f
#define NOTICE_DURATION 2.0f

/* ── Palette ─────────────────────────────────────────────────────────── */

static const Color INK = { 15, 16, 40, 255 };
static const Color PAPER = { 247, 238, 220, 255 };
static const Color ASH = { 190, 183, 208, 255 };
static const Color FLAME = { 242, 165, 65, 255 };
static const Color FLAME_CORE = { 255, 240, 194, 255 };

struct StoryView {
	Font textFont;
	Font titleFont;
	Texture2D glow;
	/* The line being read */
	const char * text;
	TextLayout layout;
	int page;
	float revealed; /* Characters of the current page already shown. */
	/* Choices */
	int selection;
	float lightY; /* The lantern light slides towards the selected choice. */
	bool lightPlaced;
	Vector2 lastMouse;
	/* What was on screen, to fade in what changes */
	char * backgroundId;
	char * spriteId;
	float backgroundAge;
	float spriteAge;
	/* Notice */
	char notice[96];
	float noticeLeft;
	float clock;
};

/* ── Helpers ─────────────────────────────────────────────────────────── */

static Font _loadFont(int pixels, int lastCodepoint) {
	static const int punctuation[] = { 0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2026, 0x20AC };
	const int extras = sizeof(punctuation) / sizeof(punctuation[0]);
	int * codepoints = (int *) malloc((lastCodepoint + extras) * sizeof(int));
	int count = 0;
	for (int c = 0x20; c <= lastCodepoint; c++) {
		if (c < 0x7F || 0xA0 <= c) codepoints[count++] = c;
	}
	for (int i = 0; i < extras; i++) codepoints[count++] = punctuation[i];
	/* On failure Raylib warns and returns its default font. */
	Font font = LoadFontEx(TextFormat("%sfonts/Alegreya.ttf", GetApplicationDirectory()), pixels, codepoints, count);
	free(codepoints);
	if (font.texture.id != GetFontDefault().texture.id) {
		GenTextureMipmaps(&font.texture);
		SetTextureFilter(font.texture, TEXTURE_FILTER_TRILINEAR);
	}
	return font;
}

static void _drawText(Font font, const char * text, float x, float y, float size, Color color) {
	DrawTextEx(font, text, (Vector2){ x, y }, size, 0, color);
}

static bool _sameText(const char * a, const char * b) {
	if (a == NULL || b == NULL) return a == b;
	return strcmp(a, b) == 0;
}

static void _replaceText(char ** target, const char * source) {
	free(*target);
	*target = NULL;
	if (source != NULL) {
		*target = (char *) malloc(strlen(source) + 1);
		strcpy(*target, source);
	}
}

static Camera2D _canvasCamera(void) {
	float width = (float) GetScreenWidth();
	float height = (float) GetScreenHeight();
	float zoom = fminf(width / CANVAS_WIDTH, height / CANVAS_HEIGHT);
	return (Camera2D){
		.offset = { (width - CANVAS_WIDTH * zoom) / 2, (height - CANVAS_HEIGHT * zoom) / 2 },
		.target = { 0, 0 },
		.rotation = 0,
		.zoom = zoom
	};
}

/** The color of a character, lightened until it can be read over the ink. */
static Color _nameColor(const char * hex) {
	unsigned int r = 0, g = 0, b = 0;
	if (hex == NULL || sscanf(hex, "#%2x%2x%2x", &r, &g, &b) != 3) return FLAME;
	float red = r, green = g, blue = b;
	for (int i = 0; i < 20 && 0.299f * red + 0.587f * green + 0.114f * blue < 150; i++) {
		red += (255 - red) * 0.1f;
		green += (255 - green) * 0.1f;
		blue += (255 - blue) * 0.1f;
	}
	return (Color){ (unsigned char) red, (unsigned char) green, (unsigned char) blue, 255 };
}

static int _pageStart(const StoryView * view) {
	return view->page * LINES_PER_PAGE;
}

static int _pageEnd(const StoryView * view) {
	int end = _pageStart(view) + LINES_PER_PAGE;
	return end < view->layout.count ? end : view->layout.count;
}

static int _pageCharacters(const StoryView * view) {
	int total = 0;
	for (int i = _pageStart(view); i < _pageEnd(view); i++) total += GetCodepointCount(view->layout.lines[i]);
	return total;
}

/* ── Drawing ─────────────────────────────────────────────────────────── */

static void _drawGlow(const StoryView * view, float x, float y, float width, float height, Color color, float strength) {
	Rectangle source = { 0, 0, (float) view->glow.width, (float) view->glow.height };
	Rectangle target = { x - width / 2, y - height / 2, width, height };
	BeginBlendMode(BLEND_ADDITIVE);
	DrawTexturePro(view->glow, source, target, (Vector2){ 0, 0 }, 0, Fade(color, strength));
	EndBlendMode();
}

static void _drawFlame(const StoryView * view, float x, float y) {
	float sway = sinf(view->clock * 5.1f) * 1.2f;
	float height = 21 + sinf(view->clock * 7.3f) * 1.8f;
	_drawGlow(view, x, y - 6, 80, 80, FLAME, 0.55f);
	DrawCircleV((Vector2){ x, y }, 6, FLAME);
	DrawTriangle((Vector2){ x + sway, y - height }, (Vector2){ x - 5.7f, y - 2 }, (Vector2){ x + 5.7f, y - 2 }, FLAME);
	DrawCircleV((Vector2){ x, y + 1 }, 3, FLAME_CORE);
}

/** Ink that rises from the bottom, in place of a box, so the picture stays whole. */
static void _drawInk(float top) {
	const float ramp = 150;
	DrawRectangleGradientV(0, (int) top, (int) CANVAS_WIDTH, (int) ramp, Fade(INK, 0), Fade(INK, 0.9f));
	DrawRectangle(0, (int) (top + ramp), (int) CANVAS_WIDTH, (int) (CANVAS_HEIGHT - top - ramp) + 1, Fade(INK, 0.9f));
}

static void _drawPicture(const StoryView * view, const Engine * engine, bool withSprite) {
	Rectangle canvas = { 0, 0, CANVAS_WIDTH, CANVAS_HEIGHT };
	DrawRectangleRec(canvas, INK);
	Texture2D background = Engine_getBackgroundTexture(engine);
	if (background.id != 0) {
		/* Fill the canvas and crop what is left over, without stretching. */
		float scale = fmaxf(CANVAS_WIDTH / background.width, CANVAS_HEIGHT / background.height);
		float width = CANVAS_WIDTH / scale, height = CANVAS_HEIGHT / scale;
		Rectangle source = { (background.width - width) / 2, (background.height - height) / 2, width, height };
		SetTextureFilter(background, TEXTURE_FILTER_BILINEAR);
		DrawTexturePro(background, source, canvas, (Vector2){ 0, 0 }, 0, WHITE);
		float darkness = 1 - view->backgroundAge / BACKGROUND_FADE;
		if (darkness > 0) DrawRectangleRec(canvas, Fade(INK, darkness));
	}
	Texture2D sprite = Engine_getSpriteTexture(engine);
	if (withSprite && sprite.id != 0) {
		float scale = SPRITE_HEIGHT / sprite.height;
		float width = sprite.width * scale;
		Rectangle source = { 0, 0, (float) sprite.width, (float) sprite.height };
		Rectangle target = { (CANVAS_WIDTH - width) / 2, CANVAS_HEIGHT - SPRITE_HEIGHT, width, SPRITE_HEIGHT };
		SetTextureFilter(sprite, TEXTURE_FILTER_BILINEAR);
		DrawTexturePro(sprite, source, target, (Vector2){ 0, 0 }, 0, Fade(WHITE, fminf(1, view->spriteAge / SPRITE_FADE)));
	}
}

static void _drawDialogue(const StoryView * view, const Engine * engine) {
	_drawInk(NAME_Y - 130);
	const char * actorId = Engine_getCurrentDialogueActor(engine);
	if (actorId != NULL) {
		Actor * actor = StoryLoader_findActor(Engine_getStory(engine), actorId);
		const char * name = (actor != NULL && actor->name != NULL) ? actor->name : actorId;
		_drawText(view->textFont, name, COLUMN_X, NAME_Y, NAME_SIZE, _nameColor(actor != NULL ? actor->color : NULL));
	}
	int left = (int) view->revealed;
	float y = TEXT_Y;
	float endX = COLUMN_X;
	for (int i = _pageStart(view); i < _pageEnd(view) && left > 0; i++) {
		const char * line = view->layout.lines[i];
		int bytes = 0;
		while (line[bytes] != '\0' && left > 0) {
			int length = 0;
			GetCodepointNext(line + bytes, &length);
			bytes += length > 0 ? length : 1;
			left--;
		}
		char * shown = (char *) malloc(bytes + 1);
		memcpy(shown, line, bytes);
		shown[bytes] = '\0';
		_drawText(view->textFont, shown, COLUMN_X, y, TEXT_SIZE, PAPER);
		endX = COLUMN_X + MeasureTextEx(view->textFont, shown, TEXT_SIZE, 0).x;
		free(shown);
		y += LINE_HEIGHT;
	}
	if (view->revealed >= _pageCharacters(view)) {
		_drawFlame(view, endX + 24, y - LINE_HEIGHT + 25);
	}
}

/**
 * Places the choices from the bottom up and returns the area of one of them.
 * Drawing and mouse input share it, so what lights up is what gets clicked.
 */
static Rectangle _choiceArea(const StoryView * view, const Engine * engine, int index) {
	int count = Engine_getChoiceCount(engine);
	float y = CHOICES_BOTTOM;
	Rectangle area = { 0 };
	for (int i = count - 1; i >= index; i--) {
		TextLayout layout = TextLayout_create(view->textFont, TEXT_SIZE, CHOICE_TEXT_WIDTH, Engine_getChoiceText(engine, i));
		float height = layout.count * LINE_HEIGHT + 2 * CHOICE_PADDING;
		y -= height;
		area = (Rectangle){ COLUMN_X - 20, y, COLUMN_WIDTH + 40, height };
		TextLayout_destroy(&layout);
	}
	return area;
}

static void _drawChoices(const StoryView * view, const Engine * engine) {
	int count = Engine_getChoiceCount(engine);
	_drawInk(_choiceArea(view, engine, 0).y - 140);
	_drawGlow(view, COLUMN_X + 230, view->lightY, 900, 150, FLAME, 0.42f);
	for (int i = 0; i < count; i++) {
		Rectangle area = _choiceArea(view, engine, i);
		bool selected = i == view->selection;
		Vector2 lamp = { COLUMN_X + 17, area.y + CHOICE_PADDING + LINE_HEIGHT / 2 };
		if (selected) {
			_drawGlow(view, lamp.x, lamp.y, 110, 110, FLAME, 0.7f);
			DrawCircleV(lamp, 17, FLAME);
		} else {
			DrawRing(lamp, 15.5f, 17, 0, 360, 48, Fade(ASH, 0.7f));
		}
		if (i < 9) {
			const char * number = TextFormat("%d", i + 1);
			Vector2 size = MeasureTextEx(view->textFont, number, HINT_SIZE, 0);
			_drawText(view->textFont, number, lamp.x - size.x / 2, lamp.y - size.y / 2, HINT_SIZE, selected ? INK : ASH);
		}
		TextLayout layout = TextLayout_create(view->textFont, TEXT_SIZE, CHOICE_TEXT_WIDTH, Engine_getChoiceText(engine, i));
		for (int k = 0; k < layout.count; k++) {
			float y = area.y + CHOICE_PADDING + k * LINE_HEIGHT + (LINE_HEIGHT - TEXT_SIZE) / 2;
			_drawText(view->textFont, layout.lines[k], CHOICE_TEXT_X, y, TEXT_SIZE, selected ? FLAME_CORE : ASH);
		}
		TextLayout_destroy(&layout);
	}
}

static void _drawTitle(const StoryView * view, const char * title, const char * hint, const char * secondHint) {
	TextLayout layout = TextLayout_create(view->titleFont, TITLE_SIZE, COLUMN_WIDTH, title);
	float y = 560 - layout.count * TITLE_LINE_HEIGHT;
	_drawInk(y - 170);
	_drawGlow(view, COLUMN_X + 260, y + layout.count * TITLE_LINE_HEIGHT / 2, 1100, 420, FLAME, 0.26f);
	for (int i = 0; i < layout.count; i++) {
		_drawText(view->titleFont, layout.lines[i], COLUMN_X, y, TITLE_SIZE, PAPER);
		y += TITLE_LINE_HEIGHT;
	}
	TextLayout_destroy(&layout);
	_drawFlame(view, COLUMN_X + 7, y + 42);
	_drawText(view->textFont, hint, COLUMN_X + 32, y + 16, TEXT_SIZE, PAPER);
	if (secondHint != NULL) {
		_drawText(view->textFont, secondHint, COLUMN_X + 32, y + 66, HINT_SIZE + 2, ASH);
	}
}

/* ── Public API ──────────────────────────────────────────────────────── */

StoryView * StoryView_create(void) {
	StoryView * view = (StoryView *) calloc(1, sizeof(StoryView));
	/* Bigger than drawn, so the text stays sharp when the window grows. */
	view->textFont = _loadFont(80, 0x17F);
	view->titleFont = _loadFont(150, 0xFF);
	Image glow = GenImageGradientRadial(256, 256, 0, WHITE, BLANK);
	view->glow = LoadTextureFromImage(glow);
	UnloadImage(glow);
	SetTextureFilter(view->glow, TEXTURE_FILTER_BILINEAR);
	return view;
}

void StoryView_destroy(StoryView * view) {
	if (view == NULL) return;
	UnloadFont(view->textFont);
	UnloadFont(view->titleFont);
	UnloadTexture(view->glow);
	TextLayout_destroy(&view->layout);
	free(view->backgroundId);
	free(view->spriteId);
	free(view);
}

void StoryView_restartText(StoryView * view) {
	TextLayout_destroy(&view->layout);
	view->text = NULL;
	view->page = 0;
	view->revealed = 0;
	view->selection = 0;
	view->lightPlaced = false;
}

bool StoryView_advanceText(StoryView * view) {
	int total = _pageCharacters(view);
	if (view->revealed < total) {
		view->revealed = (float) total;
		return true;
	}
	if (_pageEnd(view) < view->layout.count) {
		view->page++;
		view->revealed = 0;
		return true;
	}
	return false;
}

void StoryView_moveSelection(StoryView * view, const Engine * engine, int step) {
	int count = Engine_getChoiceCount(engine);
	if (count > 0) view->selection = (view->selection + step + count) % count;
}

int StoryView_getSelection(const StoryView * view) {
	return view->selection;
}

int StoryView_getHoveredChoice(const StoryView * view, const Engine * engine) {
	Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), _canvasCamera());
	int count = Engine_getChoiceCount(engine);
	for (int i = 0; i < count; i++) {
		if (CheckCollisionPointRec(mouse, _choiceArea(view, engine, i))) return i;
	}
	return -1;
}

void StoryView_notify(StoryView * view, const char * message) {
	snprintf(view->notice, sizeof(view->notice), "%s", message);
	view->noticeLeft = NOTICE_DURATION;
}

void StoryView_update(StoryView * view, const Engine * engine, float seconds) {
	view->clock += seconds;
	view->backgroundAge += seconds;
	view->spriteAge += seconds;
	if (view->noticeLeft > 0) view->noticeLeft -= seconds;

	if (!_sameText(view->backgroundId, Engine_getBackgroundId(engine))) {
		_replaceText(&view->backgroundId, Engine_getBackgroundId(engine));
		view->backgroundAge = 0;
	}
	if (!_sameText(view->spriteId, Engine_getSpriteId(engine))) {
		_replaceText(&view->spriteId, Engine_getSpriteId(engine));
		view->spriteAge = 0;
	}

	const char * text = Engine_getCurrentDialogueText(engine);
	if (text != view->text) {
		StoryView_restartText(view);
		view->text = text;
		view->layout = TextLayout_create(view->textFont, TEXT_SIZE, COLUMN_WIDTH, text);
	}
	view->revealed = fminf(view->revealed + seconds * CHARACTERS_PER_SECOND, (float) _pageCharacters(view));

	if (Engine_getChoiceCount(engine) > 0) {
		/* The mouse only takes over when it moves, so it does not fight the keyboard. */
		Vector2 mouse = GetMousePosition();
		if (mouse.x != view->lastMouse.x || mouse.y != view->lastMouse.y) {
			int hovered = StoryView_getHoveredChoice(view, engine);
			if (hovered >= 0) view->selection = hovered;
		}
		view->lastMouse = mouse;
		Rectangle area = _choiceArea(view, engine, view->selection);
		float target = area.y + area.height / 2;
		view->lightY = view->lightPlaced ? view->lightY + (target - view->lightY) * fminf(1, seconds * 14) : target;
		view->lightPlaced = true;
	}
}

void StoryView_draw(StoryView * view, const Engine * engine, Screen screen, const char * title, bool hasSave) {
	Camera2D camera = _canvasCamera();
	BeginDrawing();
	ClearBackground(BLACK);
	BeginScissorMode((int) camera.offset.x, (int) camera.offset.y,
		(int) ceilf(CANVAS_WIDTH * camera.zoom), (int) ceilf(CANVAS_HEIGHT * camera.zoom));
	BeginMode2D(camera);
	_drawPicture(view, engine, screen == SCREEN_STORY);
	if (screen == SCREEN_TITLE) {
		_drawTitle(view, title, "Clic o espacio para empezar", hasSave ? "F9 para seguir la partida guardada" : NULL);
	} else if (screen == SCREEN_ENDING) {
		DrawRectangle(0, 0, (int) CANVAS_WIDTH, (int) CANVAS_HEIGHT, Fade(INK, 0.45f));
		_drawTitle(view, "Fin", "Enter para volver a empezar", "Esc para salir");
	} else if (Engine_getChoiceCount(engine) > 0) {
		_drawChoices(view, engine);
	} else if (view->text != NULL) {
		_drawDialogue(view, engine);
	}
	if (view->noticeLeft > 0) {
		float alpha = fminf(1, view->noticeLeft * 3);
		DrawRectangleGradientV(0, 0, (int) CANVAS_WIDTH, 110, Fade(INK, 0.85f * alpha), Fade(INK, 0));
		_drawText(view->textFont, view->notice, 40, 24, HINT_SIZE + 4, Fade(PAPER, alpha));
	}
	EndMode2D();
	EndScissorMode();
	EndDrawing();
}
