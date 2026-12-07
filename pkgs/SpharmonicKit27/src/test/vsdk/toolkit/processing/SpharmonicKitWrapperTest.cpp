#include <gtest/gtest.h>
#include <jni.h>
#include <string.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicTestFunctions.h"

typedef SphericalHarmonicTestFunctions F;

extern "C" JNIEXPORT jboolean JNICALL
Java_vsdk_toolkit_processing_SpharmonicKitWrapper_executeSphericalHarmonics(
    JNIEnv *env, jclass,
    jbyteArray inImage,
    jdoubleArray outSphericalHarmonicsR,
    jdoubleArray outSphericalHarmonicsI);

/**
Stand in for a Java array: the fake JNI functions below receive a pointer
to one of these as their jarray.
*/
struct FakeJavaArray {
    int length;
    jbyte *bytes;
    jdouble *doubles;
    int releases;
    jint releaseMode;
};

static jsize JNICALL
fakeGetArrayLength(JNIEnv *, jarray array)
{
    return ((FakeJavaArray *)array)->length;
}

static jbyte *JNICALL
fakeGetByteArrayElements(JNIEnv *, jbyteArray array, jboolean *isCopy)
{
    if ( isCopy != NULL ) {
        *isCopy = JNI_FALSE;
    }
    return ((FakeJavaArray *)array)->bytes;
}

static void JNICALL
fakeReleaseByteArrayElements(JNIEnv *, jbyteArray array, jbyte *, jint mode)
{
    ((FakeJavaArray *)array)->releases++;
    ((FakeJavaArray *)array)->releaseMode = mode;
}

static void JNICALL
fakeSetDoubleArrayRegion(JNIEnv *, jdoubleArray array, jsize start,
                         jsize length, const jdouble *values)
{
    FakeJavaArray *fake = (FakeJavaArray *)array;

    ASSERT_GE(start, 0);
    ASSERT_LE(start + length, fake->length);
    memcpy(fake->doubles + start, values, sizeof(jdouble) * length);
}

/**
A JNIEnv whose function table only has what the binding uses.
*/
class FakeJniEnvironment {
  private:
    JNINativeInterface_ functions;
    JNIEnv environment;

  public:
    FakeJniEnvironment()
    {
        memset(&functions, 0, sizeof(functions));
        functions.GetArrayLength = fakeGetArrayLength;
        functions.GetByteArrayElements = fakeGetByteArrayElements;
        functions.ReleaseByteArrayElements = fakeReleaseByteArrayElements;
        functions.SetDoubleArrayRegion = fakeSetDoubleArrayRegion;
        environment.functions = &functions;
    }

    JNIEnv *get()
    {
        return &environment;
    }
};

/**
Byte image and output arrays of one call to the binding.
*/
class BindingCall {
  private:
    jbyte *pixels;
    jdouble *real;
    jdouble *imaginary;
    FakeJavaArray image;
    FakeJavaArray realOutput;
    FakeJavaArray imaginaryOutput;

  public:
    BindingCall(int numberOfPixels, int realLength, int imaginaryLength) :
        pixels(new jbyte[numberOfPixels]()),
        real(new jdouble[realLength]),
        imaginary(new jdouble[imaginaryLength])
    {
        int i;

        for ( i = 0; i < realLength; i++ ) {
            real[i] = -7.0;
        }
        for ( i = 0; i < imaginaryLength; i++ ) {
            imaginary[i] = -7.0;
        }
        image.length = numberOfPixels;
        image.bytes = pixels;
        image.doubles = NULL;
        image.releases = 0;
        image.releaseMode = -1;
        realOutput.length = realLength;
        realOutput.bytes = NULL;
        realOutput.doubles = real;
        imaginaryOutput.length = imaginaryLength;
        imaginaryOutput.bytes = NULL;
        imaginaryOutput.doubles = imaginary;
    }

    ~BindingCall()
    {
        delete[] pixels;
        delete[] real;
        delete[] imaginary;
    }

    BindingCall(const BindingCall &) = delete;
    BindingCall &operator=(const BindingCall &) = delete;

    jbyte *getPixels()
    {
        return pixels;
    }

    const jdouble *getReal() const
    {
        return real;
    }

    const jdouble *getImaginary() const
    {
        return imaginary;
    }

    const FakeJavaArray &getImage() const
    {
        return image;
    }

    jboolean run()
    {
        FakeJniEnvironment environment;

        return Java_vsdk_toolkit_processing_SpharmonicKitWrapper_executeSphericalHarmonics(
            environment.get(), NULL, (jbyteArray)&image,
            (jdoubleArray)&realOutput, (jdoubleArray)&imaginaryOutput);
    }
};

TEST(SpharmonicKitWrapperTest, ComputesTheCoefficientsOfTheJavaTestImage) {
    // Arrange: the image of the old SpharmonicKit27 Java test program
    BindingCall call(4096, 16, 16);
    const double *expected = F::getCheckerboardRealCoefficients();
    int i;
    F::fillCheckerboardBytes((signed char *)call.getPixels());

    // Action
    const jboolean done = call.run();

    // Assert
    EXPECT_EQ(JNI_TRUE, done);
    for ( i = 0; i < 16; i++ ) {
        EXPECT_DOUBLE_EQ(expected[i], call.getReal()[i]);
        EXPECT_EQ(0.0, call.getImaginary()[i]);
    }
}

TEST(SpharmonicKitWrapperTest, ReleasesTheImageWithoutCopyingItBack) {
    // Arrange
    BindingCall call(4096, 16, 16);

    // Action
    call.run();

    // Assert
    EXPECT_EQ(1, call.getImage().releases);
    EXPECT_EQ(JNI_ABORT, call.getImage().releaseMode);
}

TEST(SpharmonicKitWrapperTest, AnyNonZeroByteIsAnOnePixel) {
    // Arrange
    BindingCall minusOnes(4096, 16, 16);
    BindingCall mixed(4096, 16, 16);
    int i;
    for ( i = 0; i < 4096; i++ ) {
        if ( i % 3 != 0 ) {
            minusOnes.getPixels()[i] = -1;
            mixed.getPixels()[i] = (jbyte)(1 + i % 100);
        }
    }

    // Action
    minusOnes.run();
    mixed.run();

    // Assert
    EXPECT_TRUE(F::sameBits(minusOnes.getReal(), mixed.getReal(), 16));
    EXPECT_TRUE(F::sameBits(minusOnes.getImaginary(), mixed.getImaginary(),
                            16));
}

TEST(SpharmonicKitWrapperTest, ShortImagesArePaddedWithZeroes) {
    // Arrange
    BindingCall shortImage(100, 16, 16);
    BindingCall paddedImage(4096, 16, 16);
    int i;
    for ( i = 0; i < 100; i++ ) {
        shortImage.getPixels()[i] = 1;
        paddedImage.getPixels()[i] = 1;
    }

    // Action
    const jboolean done = shortImage.run();
    paddedImage.run();

    // Assert
    EXPECT_EQ(JNI_TRUE, done);
    EXPECT_TRUE(F::sameBits(paddedImage.getReal(), shortImage.getReal(), 16));
}

TEST(SpharmonicKitWrapperTest, PixelsBeyondTheGridAreIgnored) {
    // Arrange
    BindingCall longImage(5000, 16, 16);
    BindingCall exactImage(4096, 16, 16);
    int i;
    F::fillCheckerboardBytes((signed char *)longImage.getPixels());
    F::fillCheckerboardBytes((signed char *)exactImage.getPixels());
    for ( i = 4096; i < 5000; i++ ) {
        longImage.getPixels()[i] = 1;
    }

    // Action
    const jboolean done = longImage.run();
    exactImage.run();

    // Assert
    EXPECT_EQ(JNI_TRUE, done);
    EXPECT_TRUE(F::sameBits(exactImage.getReal(), longImage.getReal(), 16));
}

TEST(SpharmonicKitWrapperTest, WritesAsManyCoefficientsAsTheShorterArrayHolds) {
    // Arrange
    BindingCall call(4096, 4, 8);
    const double *expected = F::getCheckerboardRealCoefficients();
    int i;
    F::fillCheckerboardBytes((signed char *)call.getPixels());

    // Action
    call.run();

    // Assert
    for ( i = 0; i < 4; i++ ) {
        EXPECT_DOUBLE_EQ(expected[i], call.getReal()[i]);
        EXPECT_EQ(0.0, call.getImaginary()[i]);
    }
    for ( i = 4; i < 8; i++ ) {
        EXPECT_EQ(-7.0, call.getImaginary()[i]);
    }
}

TEST(SpharmonicKitWrapperTest, WritesAtMostAllTheCoefficients) {
    // Arrange
    BindingCall call(4096, 1100, 1100);
    F::fillCheckerboardBytes((signed char *)call.getPixels());

    // Action
    call.run();

    // Assert
    EXPECT_NE(-7.0, call.getReal()[1023]);
    EXPECT_EQ(-7.0, call.getReal()[1024]);
    EXPECT_EQ(-7.0, call.getImaginary()[1099]);
}
