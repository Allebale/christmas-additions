// The Ice Cave's trolls (Allebale, Dec 29): big, hunched, frosty blue, ice grown on their backs, tusks, a club. Their own
// frame: x to the right, y up, z forward, about 300 high. In pieces, so they walk, swing and break apart.
// Included by christmas_additions.cpp after its Mesh, ellipsoid and toy soldiers.
const Rgb kTrollSkin = {96, 132, 158}, kTrollBelly = {142, 172, 188}, kTrollDark = {62, 90, 116}, kTrollNose = {150, 128, 160}, kTrollFur = {92, 66, 48},
          kTrollFurPale = {214, 224, 236}, kTrollTusk = {240, 232, 208}, kTrollEye = {255, 214, 70}, kTrollIce = {168, 230, 255}, kTrollWood = {112, 76, 46};
const V kTrollNeck = {0, 222, 30}, kTrollHipL = {-34, 96, 0}, kTrollHipR = {34, 96, 0}, kTrollArmL = {-76, 206, 6}, kTrollArmR = {76, 206, 6};
static void trollSpike(Mesh& m, V at, V way, float r) { m.cylinder(at, add(at, way), r, 0.4f, kTrollIce, 6); }
void trollBody(Mesh& m)
{
	ellipsoid(m, v(0, 138, 2), 66, 62, 56, kTrollSkin, 20, 13);    // the belly
	ellipsoid(m, v(0, 132, 20), 50, 48, 44, kTrollBelly, 18, 11);
	ellipsoid(m, v(0, 196, 0), 76, 48, 50, kTrollSkin, 20, 12);    // the hunched shoulders
	ellipsoid(m, v(0, 214, -20), 56, 34, 36, kTrollDark, 16, 9);
	for (int k = 0; k < 16; k++) {                                 // a fur loincloth, ragged, a rope over it
		const float a = 2 * kPi * k / 16, b = 2 * kPi * (k + 1) / 16, c = (a + b) / 2, d = k % 2 ? 34.0f : 48.0f;
		const V p0 = v(sinf(a) * 60, 104, cosf(a) * 52), p1 = v(sinf(b) * 60, 104, cosf(b) * 52), q = v(sinf(c) * 63, 104 - d, cosf(c) * 55);
		m.tri(p0, q, p1, kTrollFur), m.tri(p0, p1, q, kTrollFur);
	}
	m.cylinder(v(0, 97, 0), v(0, 112, 0), 60, 63, kTrollFur, 20);
	for (int s = -1; s <= 1; s += 2)                               // tufts of frosted fur on the shoulders
		for (int k = 0; k < 5; k++)
			m.cylinder(v(s * (48.0f + k * 6), 230 - k * 5.0f, -10 + k * 6.0f), v(s * (62.0f + k * 9), 218 - k * 12.0f, -16 + k * 9.0f), 9, 1, kTrollFurPale, 6);
	trollSpike(m, v(0, 238, -34), v(0, 52, -34), 13), trollSpike(m, v(-26, 230, -40), v(-16, 40, -30), 10), trollSpike(m, v(28, 226, -42), v(20, 34, -32), 10);
	trollSpike(m, v(-10, 196, -52), v(-6, 22, -44), 11), trollSpike(m, v(20, 172, -52), v(8, 12, -36), 8);
}
void trollHead(Mesh& m)
{
	ellipsoid(m, v(0, 246, 50), 42, 38, 40, kTrollSkin, 18, 12);
	ellipsoid(m, v(0, 226, 64), 40, 23, 32, kTrollBelly, 16, 9);   // the heavy jaw
	ellipsoid(m, v(0, 248, 94), 15, 17, 21, kTrollNose, 12, 8);    // a long lump of a nose
	m.cylinder(v(-34, 266, 74), v(-4, 260, 88), 7, 8, kTrollDark, 8), m.cylinder(v(34, 266, 74), v(4, 260, 88), 7, 8, kTrollDark, 8); // brows drawn down
	m.cylinder(v(-28, 226, 90), v(28, 226, 90), 3, 3, kTrollDark, 6); // the mouth
	for (int s = -1; s <= 1; s += 2) {
		m.sphere(v(s * 17.0f, 253, 82), 8.5f, kTrollEye, 10, 6), m.sphere(v(s * 16.0f, 252, 89), 3.6f, kSoldierBlack, 6, 4);
		m.cylinder(v(s * 21.0f, 224, 88), v(s * 25.0f, 250, 95), 6, 0.6f, kTrollTusk, 8);                         // tusks
		m.cylinder(v(s * 38.0f, 252, 44), v(s * 84.0f, 272, 28), 13, 1.5f, kTrollSkin, 8);                        // ears
		m.cylinder(v(s * 40.0f, 253, 48), v(s * 70.0f, 266, 36), 7, 1, kTrollNose, 6);
	}
	for (int k = 0; k < 7; k++) { // a mop of frosted hair, icicles in it
		const float a = (k - 3) * 0.42f;
		m.cylinder(v(sinf(a) * 24, 276, 44 - fabsf(a) * 8), v(sinf(a) * 50, 288 - fabsf(a) * 16, 24 - fabsf(a) * 10), 11, 1, kTrollFurPale, 6);
	}
	trollSpike(m, v(-22, 208, 84), v(-1, -26, 2), 5), trollSpike(m, v(-6, 205, 90), v(0, -36, 2), 6), trollSpike(m, v(12, 206, 89), v(1, -24, 2), 5); // an icicle beard
}
static void trollLeg(Mesh& m, float s)
{
	m.cylinder(v(s * 34, 104, 0), v(s * 38, 46, 6), 28, 21, kTrollSkin, 12), m.sphere(v(s * 38, 46, 7), 21, kTrollSkin, 12, 7);
	m.cylinder(v(s * 38, 46, 6), v(s * 38, 14, 0), 20, 19, kTrollDark, 12);
	ellipsoid(m, v(s * 39, 12, 14), 26, 13, 36, kTrollDark, 14, 7);
	for (int k = -1; k <= 1; k++)
		m.sphere(v(s * 39 + k * 15.0f, 9, 46), 9, kTrollBelly, 8, 5); // toes
}
void trollLegL(Mesh& m) { trollLeg(m, -1); }
void trollLegR(Mesh& m) { trollLeg(m, 1); }
static void trollArm(Mesh& m, float s, V hand)
{
	const V sh = v(s * 76, 206, 6), el = v(s * 98, 142, 14);
	m.sphere(sh, 29, kTrollSkin, 14, 8), m.cylinder(sh, el, 25, 19, kTrollSkin, 12), m.sphere(el, 20, kTrollSkin, 12, 7);
	m.cylinder(el, hand, 21, 24, kTrollDark, 12), m.sphere(hand, 27, kTrollDark, 14, 8);
	for (int k = 0; k < 3; k++)
		m.sphere(add(hand, v((k - 1) * 14.0f, -12, 18)), 10, kTrollBelly, 8, 5);
}
void trollArmL(Mesh& m) { trollArm(m, -1, v(-94, 82, 34)); }
void trollArmR(Mesh& m)
{
	trollArm(m, 1, v(92, 88, 44));
	// the club: a tree's trunk, thick at its end, bands of ice, spikes
	m.cylinder(v(92, 78, 22), v(92, 116, 214), 10, 27, kTrollWood, 12), m.sphere(v(92, 116, 214), 27, kTrollWood, 12, 8);
	m.cylinder(v(92, 104, 152), v(92, 107, 168), 25, 27, kTrollIce, 12);
	for (int k = 0; k < 6; k++) {
		const float a = 2 * kPi * k / 6, x = cosf(a), y = sinf(a);
		trollSpike(m, v(92 + x * 22, 112 + y * 22, 196), v(x * 24, y * 24, 8), 7);
	}
}
