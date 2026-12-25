#ifndef __VULKAN_ROW_SUBMITTER__
#define __VULKAN_ROW_SUBMITTER__

class VulkanRowRecorder;
class VulkanSession;

/**
Computes an image by groups of rows, each one a submission of about
`SUBMISSION_TIME`: the device also draws the desktop, which waits for it, and
the driver stops the programs whose submissions take seconds. The number of
rows follows the time of the last submission.
*/
class VulkanRowSubmitter {
  private:
    /** In seconds */
    static constexpr double SUBMISSION_TIME = 0.03;

  public:
    /** Side of the groups of the compute shaders: a submission has a multiple
    of these rows, except the last one */
    static const int ROWS_PER_GROUP = 8;

    /**
    Computes the rows from `firstRow` to `lastRow` (without it) and waits for
    them; the host can then read the buffers that they wrote.
    */
    static void computeRows(
        VulkanSession &session, VulkanRowRecorder &recorder, int firstRow, int lastRow);
    /** Groups of `ROWS_PER_GROUP` that cover a number of pixels */
    static unsigned int getGroupCount(int pixels);
};

#endif
