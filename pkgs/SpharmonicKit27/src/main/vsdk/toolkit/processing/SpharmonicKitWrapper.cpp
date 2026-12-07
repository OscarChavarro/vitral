/*
JNI binding of vsdk.toolkit.processing.SpharmonicKitWrapper: computes the
spherical harmonic coefficients of a 64 x 64 binary image (bandwidth 32),
with the Legendre tables that this library has always embedded.
*/
#include <jni.h>
#include <new>
#include <stddef.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/EmbeddedLegendreCosineTables.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/LegendreCosineTables.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicTransform.h"

/**
Samples the image (one byte per pixel, row after row, at most 64 x 64):
0 for zero pixels, 1 for any other value; missing pixels stay 0. Then
computes its forward transform as real data and copies the first
coefficients (as many as the shorter output array holds, up to 32 * 32) to
outSphericalHarmonicsR and outSphericalHarmonicsI. Returns JNI_FALSE when
memory runs out or the image can not be read.
*/
extern "C" JNIEXPORT jboolean JNICALL
Java_vsdk_toolkit_processing_SpharmonicKitWrapper_executeSphericalHarmonics(
    JNIEnv *env, jclass,
    jbyteArray inImage,
    jdoubleArray outSphericalHarmonicsR,
    jdoubleArray outSphericalHarmonicsI)
{
    const LegendreCosineTables tables(
        EmbeddedLegendreCosineTables::BANDWIDTH,
        EmbeddedLegendreCosineTables::getForwardTables(),
        EmbeddedLegendreCosineTables::getInverseTables());
    const SphericalHarmonicTransform transform(tables);
    const int numberOfSamples = transform.getNumberOfSamples();
    const int numberOfCoefficients = transform.getNumberOfCoefficients();
    double *realData;
    double *imaginaryData;
    double *realResult;
    double *imaginaryResult;
    jbyte *pixels;
    int numberOfPixels;
    int numberOfOutputs;
    int i;
    bool success;

    if ( !transform.isValid() ) {
        return JNI_FALSE;
    }

    realData = new (std::nothrow) double[numberOfSamples]();
    imaginaryData = new (std::nothrow) double[numberOfSamples]();
    realResult = new (std::nothrow) double[numberOfCoefficients]();
    imaginaryResult = new (std::nothrow) double[numberOfCoefficients]();
    success = realData != NULL && imaginaryData != NULL &&
        realResult != NULL && imaginaryResult != NULL;

    if ( success ) {
        numberOfPixels = env->GetArrayLength(inImage);
        if ( numberOfPixels > numberOfSamples ) {
            numberOfPixels = numberOfSamples;
        }
        pixels = env->GetByteArrayElements(inImage, NULL);
        success = pixels != NULL;
        if ( success ) {
            for ( i = 0; i < numberOfPixels; i++ ) {
                if ( pixels[i] == 0 ) {
                    realData[i] = 0.0;
                }
                else {
                    realData[i] = 1.0;
                }
            }
            env->ReleaseByteArrayElements(inImage, pixels, JNI_ABORT);
        }
    }

    if ( success ) {
        success = transform.forward(realData, imaginaryData, realResult,
                                    imaginaryResult, true);
    }

    if ( success ) {
        numberOfOutputs = env->GetArrayLength(outSphericalHarmonicsI);
        if ( env->GetArrayLength(outSphericalHarmonicsR) < numberOfOutputs ) {
            numberOfOutputs = env->GetArrayLength(outSphericalHarmonicsR);
        }
        if ( numberOfOutputs > numberOfCoefficients ) {
            numberOfOutputs = numberOfCoefficients;
        }
        env->SetDoubleArrayRegion(outSphericalHarmonicsR, 0, numberOfOutputs,
                                  realResult);
        env->SetDoubleArrayRegion(outSphericalHarmonicsI, 0, numberOfOutputs,
                                  imaginaryResult);
    }

    delete[] realData;
    delete[] imaginaryData;
    delete[] realResult;
    delete[] imaginaryResult;

    if ( success ) {
        return JNI_TRUE;
    }
    return JNI_FALSE;
}
