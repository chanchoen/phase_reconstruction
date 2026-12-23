#include "domain/frame/distorted_camera.h"

namespace phase::domain::frame {

LensDistortionModel LensDistortion::model() const {
  return model_;
}

void LensDistortion::set_model(LensDistortionModel model) {
  model_ = model;
}

double LensDistortion::k1() const {
  return k1_;
}

void LensDistortion::set_k1(double k1) {
  k1_ = k1;
}

double LensDistortion::k2() const {
  return k2_;
}

void LensDistortion::set_k2(double k2) {
  k2_ = k2;
}

double LensDistortion::k3() const {
  return k3_;
}

void LensDistortion::set_k3(double k3) {
  k3_ = k3;
}

double LensDistortion::k4() const {
  return k4_;
}

void LensDistortion::set_k4(double k4) {
  k4_ = k4;
}

double LensDistortion::k5() const {
  return k5_;
}

void LensDistortion::set_k5(double k5) {
  k5_ = k5;
}

double LensDistortion::k6() const {
  return k6_;
}

void LensDistortion::set_k6(double k6) {
  k6_ = k6;
}

double LensDistortion::p1() const {
  return p1_;
}

void LensDistortion::set_p1(double p1) {
  p1_ = p1;
}

double LensDistortion::p2() const {
  return p2_;
}

void LensDistortion::set_p2(double p2) {
  p2_ = p2;
}

const PinholeCamera& DistortedCamera::pinhole() const {
  return pinhole_;
}

PinholeCamera& DistortedCamera::pinhole() {
  return pinhole_;
}

void DistortedCamera::set_pinhole(const PinholeCamera& pinhole) {
  pinhole_ = pinhole;
}

const LensDistortion& DistortedCamera::distortion() const {
  return distortion_;
}

LensDistortion& DistortedCamera::distortion() {
  return distortion_;
}

void DistortedCamera::set_distortion(const LensDistortion& distortion) {
  distortion_ = distortion;
}

}  // namespace phase::domain::frame
