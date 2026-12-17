struct VSInput {
  float3 Position : POSITION;
  float3 Normal : NORMAL;
  float3 UV : TEXCOORD0;
};

struct VSOutput {
  float4 position : SV_POSITION;
  float3 worldPosition : TEXCOORD;
  float3 normal : NORMAL;
  float3 color : COLOR;
};

cbuffer RootConstants : register(b0) {
  int frameIdx;
  float2 cursorPos;
  int padding;
  float3 cameraTranslationCoords;
};

cbuffer ViewMatrixBuffer : register(b1) { float4x4 view_matrix; };

// cbuffer CursorConstants : register(b1) { float2 cursorPos; };

VSOutput main(VSInput inputVertex) {

  float4x4 proj = float4x4(0.94586, 0, 0, 0, 0, 1.73205, 0, 0, 0, 0, 1.00010, 1,
                           0, 0, -0.10001, 0);

  float4x4 world = float4x4(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1);

  // float s, c;
  // sincos(frameIdx / 10000.0, s, c);
  // float3x3 rotationMatrix = float3x3(c, -s, 0, s, c, 0, 0, 0, 1);
  // return PSInput(float4(
  //     mul(inputVertex.Position, rotationMatrix) + float3(cursorPos,
  //     0.0), 1.0));
  VSOutput o;
  // o.position = mul(mul(float4(inputVertex.Position, 1), view_matrix), proj);
  o.position = mul(view_matrix, float4(inputVertex.Position, 1));
  o.position.w = o.position.z + 0.01;
  // inputVertex.Position += 10;
  // float3 pos =
  // o.position = float4(inputVertex.Position, inputVertex.Position.z + 0.1);
  o.normal = inputVertex.Normal;
  o.worldPosition = inputVertex.Position;

  return o;
}