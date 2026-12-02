struct VSInput {
  float2 position : POSITION;
};

struct PSInput {
  float4 position : SV_POSITION;
};

cbuffer RootConstants : register(b0) {
  int frameIdx;
  float2 cursorPos;
};

// cbuffer CursorConstants : register(b1) { float2 cursorPos; };

PSInput main(VSInput inputVertex) {
  float s, c;
  sincos(frameIdx / 10000.0, s, c);
  float2x2 rotationMatrix = float2x2(c, -s, s, c);
  return PSInput(
      float4(mul(inputVertex.position, rotationMatrix) + cursorPos, 0.0, 1.0));
};