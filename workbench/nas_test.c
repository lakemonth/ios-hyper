/*
 * The QMI NAS parser (drivers/board/nas.c), compiled as it is, given the serving system's answer as the modem sends it.
 * What is tested: the network's name in TLV 0x12 (the Current PLMN; 0x10 is the roaming indicator) is what the network
 * sent, cut to what is kept, and nothing in it that is not printable reaches the state the log and
 * kern.hakios.cellular_operator are made from: an escape, a line's end or a stray byte is a '?', and a zero ends the name.
 * (2026-12-14) A name in UTF-16LE (China Mobile's, on the tester's phone) comes out as UTF-8, its controls a '?' all the
 * same, cut at a whole character; Get PLMN Name's UCS-2 (plmn_text, encoding 1) likewise.
 *
 *   nas_test SCENARIO
 */
#include "fakekernel.h"
#include "board/nas.c"

static int failures;
#define CHECK(cond, ...) do { if (!(cond)) { failures++; fprintf(stderr, "FAIL %s:%d: %s: ", __FILE__, __LINE__, #cond); \
	fprintf(stderr, __VA_ARGS__); fprintf(stderr, "\n"); } } while (0)

static uint8_t frame[128];

/* An answer to Get Serving System (0x24): the result (success), registered on LTE, and the PLMN 262-02 named `name` */
static size_t
serving_system(const void *name, uint8_t length)
{
	size_t at = 7;

	memset(frame, 0, sizeof(frame));
	frame[0] = 2;                           /* an answer */
	frame[1] = 1;                           /* transaction 1 */
	frame[3] = 0x24;
	frame[at++] = 2, frame[at++] = 4, frame[at++] = 0;              /* the result: 0, 0 */
	at += 4;
	frame[at++] = 1, frame[at++] = 6, frame[at++] = 0;              /* the serving system: registered, CS, PS, 3GPP, 1 radio: LTE */
	frame[at++] = 1, frame[at++] = 1, frame[at++] = 1, frame[at++] = 3, frame[at++] = 1, frame[at++] = 8;
	frame[at++] = 0x12, frame[at++] = (uint8_t)(5 + length), frame[at++] = 0;
	frame[at++] = 262 & 0xff, frame[at++] = 262 >> 8, frame[at++] = 2, frame[at++] = 0, frame[at++] = length;
	memcpy(frame + at, name, length);
	at += length;
	frame[5] = (uint8_t)(at - 7);
	frame[6] = (uint8_t)((at - 7) >> 8);
	return at;
}

static bool
all_printable(const char *name)
{
	for (const char *c = name; *c != 0; c++) {
		if ((uint8_t)*c < 0x20 || (uint8_t)*c > 0x7e) {
			return false;
		}
	}
	return true;
}

static void
plain_name(void)
{
	struct hakios_nas_state state = { 0 };

	CHECK(hakios_nas_apply(&state, frame, serving_system("Telekom.de", 10)) == 1, "a change");
	CHECK(state.registered && state.mcc == 262 && state.mnc == 2, "registered with 262-02 (%u-%u)", state.mcc, state.mnc);
	CHECK(strcmp(state.operator_name, "Telekom.de") == 0, "the name as sent: \"%s\"", state.operator_name);
	CHECK(hakios_nas_apply(&state, frame, serving_system("Telekom.de", 10)) == 0, "the same again: no change");
}

static void
escape_in_name(void)
{
	static const char name[] = "Op\x1b[2J\x1b]0;x\x07\r\nnet";
	struct hakios_nas_state state = { 0 };

	CHECK(hakios_nas_apply(&state, frame, serving_system(name, sizeof(name) - 1)) == 1, "a change");
	CHECK(all_printable(state.operator_name), "nothing but printable ASCII kept");
	CHECK(strcmp(state.operator_name, "Op?[2J?]0;x???net") == 0, "each such byte a '?': \"%s\"", state.operator_name);
}

static void
utf8_and_zero(void)
{
	static const uint8_t name[] = { 'C', 'a', 'f', 0xc3, 0xa9, 0x7f, ' ', 'M', 0, 'X', 'Y' };
	struct hakios_nas_state state = { 0 };

	CHECK(hakios_nas_apply(&state, frame, serving_system(name, sizeof(name))) == 1, "a change");
	CHECK(strcmp(state.operator_name, "Caf??? M") == 0, "bytes of UTF-8 and DEL a '?', a zero the end: \"%s\"", state.operator_name);
}

static void
long_name(void)
{
	char name[60];
	struct hakios_nas_state state = { 0 };

	memset(name, 'n', sizeof(name));
	name[10] = '\n';
	CHECK(hakios_nas_apply(&state, frame, serving_system(name, sizeof(name))) == 1, "a change");
	CHECK(strlen(state.operator_name) == sizeof(state.operator_name) - 1, "cut to what is kept (%zu)", strlen(state.operator_name));
	CHECK(all_printable(state.operator_name), "nothing but printable ASCII kept");
}

/* 中国移动 (China Mobile) as the tester's modem sends it */
static const uint8_t china_mobile[] = { 0x2d, 0x4e, 0xfd, 0x56, 0xfb, 0x79, 0xa8, 0x52 };

static void
utf16_chinese(void)
{
	struct hakios_nas_state state = { 0 };

	CHECK(hakios_nas_apply(&state, frame, serving_system(china_mobile, sizeof(china_mobile))) == 1, "a change");
	CHECK(strcmp(state.operator_name, "\xe4\xb8\xad\xe5\x9b\xbd\xe7\xa7\xbb\xe5\x8a\xa8") == 0, "中国移动 in UTF-8: \"%s\"",
	    state.operator_name);
}

static void
utf16_ascii(void)
{
	static const uint8_t name[] = { 'T', 0, '-', 0, 'M', 0, 'o', 0, 'b', 0, 'i', 0, 'l', 0, 'e', 0 };
	struct hakios_nas_state state = { 0 };

	CHECK(hakios_nas_apply(&state, frame, serving_system(name, sizeof(name))) == 1, "a change");
	CHECK(strcmp(state.operator_name, "T-Mobile") == 0, "UTF-16 ASCII: \"%s\"", state.operator_name);
}

static void
utf16_control(void)
{
	static const uint8_t name[] = { 0x2d, 0x4e, 0x1b, 0x00, 0xfd, 0x56, 0x0a, 0x00 };
	struct hakios_nas_state state = { 0 };

	CHECK(hakios_nas_apply(&state, frame, serving_system(name, sizeof(name))) == 1, "a change");
	CHECK(strcmp(state.operator_name, "\xe4\xb8\xad?\xe5\x9b\xbd?") == 0, "an escape and a line's end a '?': \"%s\"",
	    state.operator_name);
}

static void
latin1_not_utf16(void)
{
	static const char name[] = "Telef\xf3nica";     /* even, one byte outside ASCII: pairs give a private-use character */
	struct hakios_nas_state state = { 0 };

	CHECK(hakios_nas_apply(&state, frame, serving_system(name, sizeof(name) - 1)) == 1, "a change");
	CHECK(strcmp(state.operator_name, "Telef?nica") == 0, "bytes, the stray one a '?': \"%s\"", state.operator_name);
}

static void
utf16_cut_whole(void)
{
	uint8_t name[24];
	struct hakios_nas_state state = { 0 };

	for (unsigned i = 0; i < sizeof(name); i += 8) memcpy(name + i, china_mobile, 8);      /* 12 characters, 36 bytes of UTF-8 */
	CHECK(hakios_nas_apply(&state, frame, serving_system(name, sizeof(name))) == 1, "a change");
	CHECK(strlen(state.operator_name) == 30, "cut at a whole character: 10 of 12 (%zu bytes)", strlen(state.operator_name));
}

static void
plmn_ucs2(void)
{
	char out[32];

	CHECK(plmn_text(out, sizeof(out), 1, china_mobile, sizeof(china_mobile), false, 0) == 12, "12 bytes");
	CHECK(strcmp(out, "\xe4\xb8\xad\xe5\x9b\xbd\xe7\xa7\xbb\xe5\x8a\xa8") == 0, "Get PLMN Name's UCS-2 as UTF-8: \"%s\"", out);
	CHECK(plmn_text(out, sizeof(out), 1, (const uint8_t *)"S\0w\0i\0s\0s\0", 10, false, 0) == 5 && strcmp(out, "Swiss") == 0,
	    "ASCII in UCS-2 as before: \"%s\"", out);
}

/* (2026-12-16, issue #7) an answer (success) to MESSAGE with the COUNT TLVs of one to six bytes given */
struct tlv { uint8_t type, size, bytes[6]; };

static size_t
answer(uint8_t message, const struct tlv *tlvs, unsigned count)
{
	size_t at = 14;

	memset(frame, 0, sizeof(frame));
	frame[0] = 2, frame[1] = 1, frame[3] = message;
	frame[7] = 2, frame[8] = 4;
	for (unsigned i = 0; i < count; i++) {
		frame[at++] = tlvs[i].type, frame[at++] = tlvs[i].size, frame[at++] = 0;
		memcpy(frame + at, tlvs[i].bytes, tlvs[i].size);
		at += tlvs[i].size;
	}
	frame[5] = (uint8_t)(at - 7);
	return at;
}

#define APPLY(state, message, ...) hakios_nas_apply(state, frame, answer(message, (const struct tlv[]){ __VA_ARGS__ }, \
	sizeof((const struct tlv[]){ __VA_ARGS__ }) / sizeof(struct tlv)))
#define LTE_90  { 0x14, 6, { 0xc4, 0xf6, 0xa6, 0xff, 0, 0 } }           /* RSSI -60, RSRQ -10, RSRP -90 */
#define NR_NONE { 0x17, 4, { 0x00, 0x80, 0, 0 } }                       /* the NR leg's strength: none (0x8000) */
#define NR_81   { 0x17, 4, { 0xaf, 0xff, 0, 0 } }                       /* -81 dBm */

static void
registered_on_lte(struct hakios_nas_state *state)
{
	memset(state, 0, sizeof(*state));
	hakios_nas_apply(state, frame, serving_system("Net", 3));
	APPLY(state, 0x4f, LTE_90, NR_NONE);
}

/* the NR strength's TLV is there on plain LTE too: LTE is shown */
static void
lte_stays_lte(void)
{
	struct hakios_nas_state state;

	registered_on_lte(&state);
	CHECK(state.radio_interface == 8 && state.dbm == -90 && state.bars == 4, "LTE, -90 dBm (radio %u, %d)", state.radio_interface, state.dbm);
	APPLY(&state, 0x4d, { 0x4e, 1, { 0 } }, { 0x4f, 1, { 0 } });
	APPLY(&state, 0x4f, LTE_90, NR_NONE);
	CHECK(state.radio_interface == 8, "the cell offers no 5G: LTE (radio %u)", state.radio_interface);
	APPLY(&state, 0x4d, { 0x4e, 1, { 1 } }, { 0x4f, 1, { 1 } });
	APPLY(&state, 0x4f, LTE_90, NR_NONE);
	CHECK(state.radio_interface == 8, "offered, but not to this phone: LTE (radio %u)", state.radio_interface);
}

/* 5G while the cell offers it, the leg measured or not; the strength is the LTE anchor's; LTE again after three answers without */
static void
offered_is_5g(void)
{
	struct hakios_nas_state state;

	registered_on_lte(&state);
	APPLY(&state, 0x4d, { 0x4e, 1, { 1 } }, { 0x4f, 1, { 0 } });
	for (unsigned i = 0; i < 20; i++) {
		APPLY(&state, 0x4f, LTE_90, NR_NONE);
		CHECK(state.radio_interface == 12 && state.dbm == -90, "5G kept, answer %u (radio %u, %d dBm)", i, state.radio_interface, state.dbm);
	}
	for (unsigned i = 0; i < 3; i++) {
		APPLY(&state, 0x4d, { 0x4e, 1, { 0 } }, { 0x4f, 1, { 0 } });
		APPLY(&state, 0x4f, LTE_90, NR_NONE);
		CHECK(state.radio_interface == (i < 2 ? 12 : 8), "no longer offered, answer %u (radio %u)", i, state.radio_interface);
	}
}

/* a modem that does not say: the measured leg, kept over four answers without it, as before */
static void
measured_leg(void)
{
	struct hakios_nas_state state;

	registered_on_lte(&state);
	APPLY(&state, 0x4f, LTE_90, NR_81);
	CHECK(state.radio_interface == 12 && state.dbm == -90, "5G, the anchor's strength (radio %u, %d)", state.radio_interface, state.dbm);
	for (unsigned i = 1; i <= 5; i++) {
		APPLY(&state, 0x4f, LTE_90, NR_NONE);
		CHECK(state.radio_interface == (i < 5 ? 12 : 8), "missing %u times (radio %u)", i, state.radio_interface);
	}
}

/* "radio 0, -128 dBm" before there is a cell is no reading; the old question's real answers still are */
static void
no_radio_no_signal(void)
{
	struct hakios_nas_state state = { 0 };

	hakios_nas_apply(&state, frame, serving_system("Net", 3));
	CHECK(APPLY(&state, 0x20, { 0x01, 2, { 0x80, 0 } }) == 0, "nothing changes");
	CHECK(!state.has_signal && state.bars == 0, "no signal, no bars (%u)", state.bars);
	CHECK(APPLY(&state, 0x20, { 0x01, 2, { 0xa6, 8 } }) == 1 && state.dbm == -90 && state.radio_interface == 8, "LTE -90 taken (%d, %u)",
	    state.dbm, state.radio_interface);
}

/* two NAS instances keep independent 5G / LTE parser state */
static void
dual_sim_isolated(void)
{
	struct hakios_nas_state sim1, sim2;

	registered_on_lte(&sim1);
	registered_on_lte(&sim2);
	APPLY(&sim1, 0x4d, { 0x4e, 1, { 1 } }, { 0x4f, 1, { 0 } });
	APPLY(&sim1, 0x4f, LTE_90, NR_NONE);
	APPLY(&sim2, 0x4d, { 0x4e, 1, { 0 } }, { 0x4f, 1, { 0 } });
	APPLY(&sim2, 0x4f, LTE_90, NR_NONE);
	CHECK(sim1.radio_interface == 12 && sim1.dbm == -90, "SIM1 stays 5G (radio %u, %d)", sim1.radio_interface, sim1.dbm);
	CHECK(sim2.radio_interface == 8 && sim2.dbm == -90, "SIM2 stays LTE (radio %u, %d)", sim2.radio_interface, sim2.dbm);
}

/* 5G SA: NR5G Service Status Info (0x4a=2) and NR-only signal info (0x17) work even after legacy 0x20 */
static void
sa_5g_direct(void)
{
	struct hakios_nas_state state = { 0 };

	hakios_nas_apply(&state, frame, serving_system("5GSA", 4));
	APPLY(&state, 0x20, { 0x01, 2, { 0xa6, 8 } });
	APPLY(&state, 0x4d, { 0x4a, 1, { 2 } });
	CHECK(APPLY(&state, 0x4f, NR_81) == 1, "5G SA NR signal accepted");
	CHECK(state.radio_interface == 12 && state.dbm == -81 && state.bars == 4, "5G SA -81 dBm 4 bars (radio %u, %d, %u)",
	    state.radio_interface, state.dbm, state.bars);
}

static uint8_t sent_packets[8][32];
static size_t sent_lengths[8];
static unsigned sent_count;
static void (*saved_recv_cb)(void *, uint32_t, uint32_t, const void *, size_t);
static void (*saved_server_cb)(void *, bool, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
static void *saved_server_ctx;

static struct hakios_qrtr_port *
mock_open(void (*recv)(void *, uint32_t, uint32_t, const void *, size_t),
    void (*srv)(void *, bool, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t), void *ctx)
{
	saved_recv_cb = recv;
	saved_server_cb = srv;
	saved_server_ctx = ctx;
	return (struct hakios_qrtr_port *)1;
}

static int
mock_lookup(struct hakios_qrtr_port *port, uint32_t service, uint32_t version, uint32_t instance)
{
	(void)port; (void)service; (void)version; (void)instance;
	return 0;
}

static int
mock_send(struct hakios_qrtr_port *port, uint32_t node, uint32_t dst, const void *data, size_t len)
{
	(void)port; (void)node; (void)dst;
	if (sent_count < 8 && len <= sizeof(sent_packets[0])) {
		memcpy(sent_packets[sent_count], data, len);
		sent_lengths[sent_count] = len;
		sent_count++;
	}
	return 0;
}

static void
mock_close(struct hakios_qrtr_port *port)
{
	(void)port;
}

static void
sub_bind_sent(void)
{
	static const struct hakios_qrtr_ops ops = { .open = mock_open, .lookup = mock_lookup, .send = mock_send, .close = mock_close };
	struct hakios_nas_client client;

	sent_count = 0;
	CHECK(hakios_nas_client_open_sub(&client, &ops, 2, NULL, NULL) == 0, "open sub 2");
	saved_server_cb(saved_server_ctx, true, 3, 1, 0, 0, 10);
	CHECK(sent_count >= 5, "bind + 4 poll requests sent (%u)", sent_count);
	CHECK(sent_lengths[0] == 11 && sent_packets[0][3] == 0x45 && sent_packets[0][4] == 0x00 &&
	    sent_packets[0][7] == 0x01 && sent_packets[0][8] == 1 && sent_packets[0][10] == 1,
	    "first frame is NAS Bind Subscription (0x45) for secondary SIM");
	hakios_nas_client_close(&client);
}

static void
sub_ind_ignored(void)
{
	static const struct hakios_qrtr_ops ops = { .open = mock_open, .lookup = mock_lookup, .send = mock_send, .close = mock_close };
	struct hakios_nas_client client;
	uint8_t bind_fail[14] = { 2, 1, 0, 0x45, 0x00, 7, 0, 2, 4, 0, 1, 0, 0x10, 0 };
	uint8_t ind[64];
	size_t len;

	sent_count = 0;
	CHECK(hakios_nas_client_open_sub(&client, &ops, 2, NULL, NULL) == 0, "open sub 2");
	saved_server_cb(saved_server_ctx, true, 3, 1, 0, 0, 10);
	CHECK(client.bound, "bound set after initial poll");
	saved_recv_cb(saved_server_ctx, 0, 10, bind_fail, sizeof(bind_fail));
	CHECK(!client.bound, "failed bind resets bound for retry");
	len = serving_system("Mobile", 6);
	CHECK(len <= sizeof(ind), "ind buffer fits");
	memcpy(ind, frame, len);
	ind[0] = 4;
	saved_recv_cb(saved_server_ctx, 0, 10, ind, len);
	CHECK(!client.state.registered, "unsolicited indication ignored on bound client");
	len = serving_system("Telecom", 7);
	saved_recv_cb(saved_server_ctx, 0, 10, frame, len);
	CHECK(client.state.registered && strcmp(client.state.operator_name, "Telecom") == 0,
	    "polled response applied on bound client");
	hakios_nas_client_close(&client);
}

int
main(int argc, char **argv)
{
	static const struct { const char *name; void (*run)(void); } scenarios[] = {
		{ "plain_name", plain_name }, { "escape_in_name", escape_in_name }, { "utf8_and_zero", utf8_and_zero },
		{ "long_name", long_name }, { "utf16_chinese", utf16_chinese }, { "utf16_ascii", utf16_ascii },
		{ "utf16_control", utf16_control }, { "latin1_not_utf16", latin1_not_utf16 }, { "utf16_cut_whole", utf16_cut_whole },
		{ "plmn_ucs2", plmn_ucs2 }, { "lte_stays_lte", lte_stays_lte }, { "offered_is_5g", offered_is_5g },
		{ "measured_leg", measured_leg }, { "no_radio_no_signal", no_radio_no_signal },
		{ "dual_sim_isolated", dual_sim_isolated }, { "sa_5g_direct", sa_5g_direct }, { "sub_bind_sent", sub_bind_sent },
		{ "sub_ind_ignored", sub_ind_ignored },
	};

	if (argc < 2) {
		for (unsigned i = 0; i < sizeof(scenarios) / sizeof(scenarios[0]); i++) {
			printf("%s\n", scenarios[i].name);
		}
		return 0;
	}
	for (unsigned i = 0; i < sizeof(scenarios) / sizeof(scenarios[0]); i++) {
		if (strcmp(argv[1], scenarios[i].name) == 0) {
			scenarios[i].run();
			fprintf(stderr, "%-16s %s\n", argv[1], failures ? "FAILED" : "ok");
			return failures ? 1 : 0;
		}
	}
	fprintf(stderr, "no scenario %s\n", argv[1]);
	return 2;
}
