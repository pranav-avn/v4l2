#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>

#define DEVICE_PATH "/dev/video0"
#define WIDTH 640
#define HEIGHT 480

// interrupt handling
static int xioctl(int fh, int request, void *arg) {
    int r;
    do {
        r = ioctl(fh, request, arg);
    } while (-1 == r && EINTR == errno);
    return r;
}

int main() {
    // "everything is a file" hehe
    int fd = open(DEVICE_PATH, O_RDWR | O_NONBLOCK, 0);
    if (fd == -1) {
        perror("Opening video device");
        return 1;
    }
    printf("Camera opened successfully (fd: %d)\n", fd);

    struct v4l2_format fmt = {0};
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = WIDTH;
    fmt.fmt.pix.height = HEIGHT;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV; // YUV 4:2:2
    fmt.fmt.pix.field = V4L2_FIELD_NONE;

    if (xioctl(fd, VIDIOC_S_FMT, &fmt) == -1) {
        perror("Setting Pixel Format");
        return 1;
    }
    printf("Format set: %dx%d YUYV\n", fmt.fmt.pix.width, fmt.fmt.pix.height);

    struct v4l2_requestbuffers req = {0};
    req.count = 1;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;

    if (xioctl(fd, VIDIOC_REQBUFS, &req) == -1) {
        perror("Requesting Buffer");
        return 1;
    }

    struct v4l2_buffer buf = {0};
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;
    buf.index = 0;

    if (xioctl(fd, VIDIOC_QUERYBUF, &buf) == -1) {
        perror("Querying Buffer");
        return 1;
    }

    void *buffer_start = mmap(NULL, buf.length, 
                              PROT_READ | PROT_WRITE, 
                              MAP_SHARED, fd, buf.m.offset);
    
    if (buffer_start == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    printf("Buffer mapped at address %p\n", buffer_start);

    if (xioctl(fd, VIDIOC_QBUF, &buf) == -1) {
        perror("Queue Buffer");
        return 1;
    }

    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (xioctl(fd, VIDIOC_STREAMON, &type) == -1) {
        perror("Start Capture");
        return 1;
    }

    printf("Waiting for frame...\n");
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(fd, &fds);
    struct timeval tv = { .tv_sec = 2, .tv_usec = 0 };
    int r = select(fd + 1, &fds, NULL, NULL, &tv);
    
    if (r == -1) {
        perror("Waiting for Frame");
        return 1;
    }

    if (xioctl(fd, VIDIOC_DQBUF, &buf) == -1) {
        perror("Retrieving Frame");
        return 1;
    }
    printf("Frame captured! Bytes used: %d\n", buf.bytesused);

    FILE *outfile = fopen("raw_frame.yuyv", "wb");
    if (outfile) {
        fwrite(buffer_start, buf.bytesused, 1, outfile);
        fclose(outfile);
        printf("Saved to 'raw_frame.yuyv'\n");
    }

    xioctl(fd, VIDIOC_STREAMOFF, &type);
    munmap(buffer_start, buf.length);
    close(fd);
    
    return 0;
}