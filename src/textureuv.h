#ifndef TEXTUREUV_H
#define TEXTUREUV_H

// PS2 cTextureUV: one texture coordinate pair. It replaces the per-unit u/v structs (plan 12-13 S3, sco16).
// SIZE 0x08
struct cTextureUV {
	cTextureUV() {}
	cTextureUV(float p_u, float p_v)
	{
		m_u = p_u;
		m_v = p_v;
	}

	float m_u; // 0x00
	float m_v; // 0x04
};

#endif // TEXTUREUV_H
