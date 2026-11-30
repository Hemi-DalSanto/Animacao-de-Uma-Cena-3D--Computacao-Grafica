#include "Camera.h"

#include <algorithm>
#include <cmath>

namespace {
const Vec3 kWorldUp{0, 1, 0};

// Valores iniciais (também usados pelo reset)
constexpr float kDefaultFov = 60.0f;
constexpr float kDefaultNear = 0.1f;
constexpr float kDefaultFar = 100.0f;
constexpr float kStartAzimuth = 30.0f;
constexpr float kStartElevation = 15.0f;
constexpr float kStartDistance = 4.0f;
const Vec3 kFreeStartPosition{2.5f, 1.6f, 4.0f};

// Limites
constexpr float kMaxPitch = 89.0f;  // evita olhar exatamente para cima/baixo (lookAt degenera)
constexpr float kMinElevation = -10.0f;
constexpr float kMaxElevation = 85.0f;
constexpr float kMinDistance = 0.8f;
constexpr float kMaxDistance = 40.0f;
constexpr float kMinFov = 10.0f;
constexpr float kMaxFov = 110.0f;
constexpr float kFovPerScrollTick = 3.0f;

// Quão rápido cada grandeza alcança o alvo (maior = mais firme, menor = mais suave)
constexpr float kLookSmoothing = 18.0f;
constexpr float kMoveSmoothing = 8.0f;
constexpr float kOrbitSmoothing = 10.0f;
constexpr float kTargetFollowSmoothing = 5.0f;
constexpr float kFovSmoothing = 10.0f;
constexpr float kModeBlendSeconds = 0.35f;
}  // namespace

Camera::Camera() { reset(); }

void Camera::reset() {
    fov_ = targetFov_ = kDefaultFov;
    near_ = kDefaultNear;
    far_ = kDefaultFar;
    velocity_ = {};
    blend_ = 1;

    azimuth_ = targetAzimuth_ = kStartAzimuth;
    elevation_ = targetElevation_ = kStartElevation;
    distance_ = targetDistance_ = kStartDistance;
    smoothTarget_ = orbitTarget_;

    if (mode_ == Mode::Orbit) {
        position_ = orbitPosition();
        yaw_ = -azimuth_;
        pitch_ = -elevation_;
    } else {
        position_ = kFreeStartPosition;
        lookAtPoint(orbitTarget_);
    }
    targetYaw_ = yaw_;
    targetPitch_ = pitch_;
}

void Camera::toggleMode() {
    if (mode_ == Mode::Free) {
        mode_ = Mode::Orbit;
        // Calcula a órbita a partir de onde a câmera já está, para não dar pulo.
        smoothTarget_ = orbitTarget_;
        Vec3 offset = position_ - smoothTarget_;
        float dist = std::max(length(offset), 1e-4f);
        distance_ = dist;
        elevation_ = degrees(std::asin(clampf(offset.y / dist, -1.0f, 1.0f)));
        azimuth_ = degrees(std::atan2(offset.x, offset.z));
        // Se estiver fora dos limites, o alvo fica dentro e a câmera desliza até lá.
        targetDistance_ = clampf(distance_, kMinDistance, kMaxDistance);
        targetElevation_ = clampf(elevation_, kMinElevation, kMaxElevation);
        targetAzimuth_ = azimuth_;
        blendFromYaw_ = yaw_;
        blendFromPitch_ = pitch_;
        blend_ = 0;
    } else {
        mode_ = Mode::Free;
        // A posição e a orientação continuam as mesmas; só muda quem controla.
        targetYaw_ = yaw_;
        targetPitch_ = pitch_;
        velocity_ = {};
    }
}

void Camera::update(float dt, const CameraInput& in) {
    targetFov_ = clampf(targetFov_ - in.zoom * kFovPerScrollTick, kMinFov, kMaxFov);
    fov_ = mixf(fov_, targetFov_, smoothFactor(kFovSmoothing, dt));

    if (mode_ == Mode::Free)
        updateFree(dt, in);
    else
        updateOrbit(dt, in);
}

void Camera::updateFree(float dt, const CameraInput& in) {
    // Olhar: o mouse e as setas mudam o alvo; a orientação real persegue o alvo.
    targetYaw_ += in.mouseDx * mouseSensitivity + in.turnX * turnSpeed * dt;
    targetPitch_ += -in.mouseDy * mouseSensitivity + in.turnY * turnSpeed * dt;
    targetPitch_ = clampf(targetPitch_, -kMaxPitch, kMaxPitch);
    float k = smoothFactor(kLookSmoothing, dt);
    yaw_ = mixf(yaw_, targetYaw_, k);
    pitch_ = mixf(pitch_, targetPitch_, k);

    // Andar: direção desejada no referencial da câmera; a velocidade acelera e freia aos poucos.
    Vec3 wish = front() * in.move.z + right() * in.move.x + kWorldUp * in.move.y;
    float len = length(wish);
    if (len > 1.0f) wish = wish / len;  // na diagonal não fica mais rápido
    float speed = moveSpeed * (in.fast ? fastMultiplier : 1.0f);
    velocity_ = lerp(velocity_, wish * speed, smoothFactor(kMoveSmoothing, dt));
    position_ += velocity_ * dt;
}

void Camera::updateOrbit(float dt, const CameraInput& in) {
    float step = orbitSpeed * (in.fast ? fastMultiplier : 1.0f) * dt;

    // A/D e setas giram em volta; Q/E e setas sobem/descem; arrastar o mouse "pega" o modelo.
    targetAzimuth_ += (in.move.x + in.turnX) * step - in.mouseDx * mouseSensitivity;
    targetElevation_ += (in.move.y + in.turnY) * step + in.mouseDy * mouseSensitivity;
    targetElevation_ = clampf(targetElevation_, kMinElevation, kMaxElevation);
    // W/S aproximam/afastam (multiplicativo: perto anda devagar, longe anda rápido)
    float zoomMul = in.fast ? fastMultiplier : 1.0f;
    targetDistance_ *= std::exp(-in.move.z * zoomSpeed * zoomMul * dt);
    targetDistance_ = clampf(targetDistance_, kMinDistance, kMaxDistance);

    float k = smoothFactor(kOrbitSmoothing, dt);
    azimuth_ = mixf(azimuth_, targetAzimuth_, k);
    elevation_ = mixf(elevation_, targetElevation_, k);
    distance_ = mixf(distance_, targetDistance_, k);
    smoothTarget_ = lerp(smoothTarget_, orbitTarget_, smoothFactor(kTargetFollowSmoothing, dt));

    position_ = orbitPosition();

    // Olhando para o alvo: yaw = -azimute, pitch = -elevação.
    float wantYaw = -azimuth_;
    float wantPitch = -elevation_;
    if (blend_ < 1.0f) {
        blend_ = std::min(1.0f, blend_ + dt / kModeBlendSeconds);
        float w = smoothstep01(blend_);
        yaw_ = blendFromYaw_ + wrapDegrees(wantYaw - blendFromYaw_) * w;
        pitch_ = mixf(blendFromPitch_, wantPitch, w);
    } else {
        yaw_ = wantYaw;
        pitch_ = wantPitch;
    }
    targetYaw_ = yaw_;
    targetPitch_ = pitch_;
    velocity_ = {};
}

Vec3 Camera::orbitPosition() const {
    float az = radians(azimuth_), el = radians(elevation_);
    // azimute 0 = câmera na frente do alvo (+Z), olhando para -Z
    Vec3 dir{std::cos(el) * std::sin(az), std::sin(el), std::cos(el) * std::cos(az)};
    return smoothTarget_ + dir * distance_;
}

void Camera::lookAtPoint(const Vec3& p) {
    Vec3 d = normalize(p - position_);
    pitch_ = degrees(std::asin(clampf(d.y, -1.0f, 1.0f)));
    yaw_ = degrees(std::atan2(d.x, -d.z));
}

Vec3 Camera::front() const {
    float y = radians(yaw_), p = radians(pitch_);
    return {std::sin(y) * std::cos(p), std::sin(p), -std::cos(y) * std::cos(p)};
}

Vec3 Camera::right() const { return normalize(cross(front(), kWorldUp)); }

Mat4 Camera::viewMatrix() const { return lookAt(position_, position_ + front(), kWorldUp); }

Mat4 Camera::projectionMatrix(float aspect) const { return perspective(fov_, aspect, near_, far_); }

void Camera::setProjection(float fovDeg, float zNear, float zFar) {
    fov_ = targetFov_ = clampf(fovDeg, kMinFov, kMaxFov);
    near_ = std::max(zNear, 0.001f);
    far_ = std::max(zFar, near_ * 2.0f);
}

void Camera::scaleNear(float factor) { near_ = clampf(near_ * factor, 0.01f, far_ * 0.5f); }

void Camera::scaleFar(float factor) { far_ = clampf(far_ * factor, near_ * 2.0f, 2000.0f); }
