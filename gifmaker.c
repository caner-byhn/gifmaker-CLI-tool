#include <stdlib.h>
#include <stdio.h>
#include <string.h>


#define DEFAULT_SCALE 640;
#define DEFAULT_FRAMERATE 20;


static int filename_is_unsafe(const char *filename) {
    const char *dangerous = "|&;`$(){}[]<>!#~*?\\'\"";
    for (const char *p = filename; *p; p++) {
        if (strchr(dangerous, *p)) return 1;
    }
    return 0;
}


static int get_input_video_framerate(const char *input_filename, int *framerate) {
    char command [2048];

    snprintf(
        command,
        sizeof(command),
        "ffprobe -v error -select_streams v:0 "
        "-show_entries stream=r_frame_rate "
        "-of default=noprint_wrappers=1:nokey=1 \"%s\"",
        input_filename
    );

    FILE *fp = popen(command, "r");

    if (!fp) return -1;

    char buffer[2048];

    if (!fgets(buffer, sizeof(buffer), fp)) {
        pclose(fp);
        return -1;
    }

    printf("Input video framerate: %s\n", buffer);
    pclose(fp);

    int num, den;
    if (sscanf(buffer, "%d/%d", &num, &den) != 2) return -1;
    if (den == 0) return -1;

    float fps = (float)num / den;
    int fps_out = (int)(fps + 0.5f);

    if (fps_out < 1) fps_out = 1;
    else if (fps_out > 30) {
        int source_fps = fps_out;
        for (int divisor = 2; divisor <= source_fps; divisor++) {
            int candidate = source_fps / divisor;
            if (source_fps % divisor == 0 && candidate <= 30) {
                fps_out = candidate;
                break;
            }
        }
    }

    *framerate = fps_out;

    return 0;
}

static int generate_palette(const char *input_filename, const int framerate, int *scale_ptr) {
    int scale = 0;
    if (scale_ptr == NULL) {
        scale = DEFAULT_SCALE;
    }
    else {
        scale = *scale_ptr;
    }

    #ifdef _WIN32
        system("del palette.png");
    #else
        system("rm -f palette.png");
    #endif

    char command [2048];
    snprintf(
        command,
        sizeof(command),
        "ffmpeg -y -i \"%s\" -vf "
        "\"fps=%d,scale=%d:-1:flags=lanczos,palettegen\" palette.png",
        input_filename,
        framerate,
        scale
    );

    return system(command);
}

static int generate_gif(const char *input_filename, const char *output_filename, const int framerate, int *scale_ptr) {
    int scale = 0;
    if (scale_ptr == NULL) {
        scale = DEFAULT_SCALE;
    }
    else {
        scale = *scale_ptr;
    }

    char command[2048];
    snprintf(
        command,
        sizeof(command),
        "ffmpeg -y -i \"%s\" -i palette.png -lavfi "
        "\"fps=%d,scale=%d:-1:flags=lanczos[x];[x][1:v]paletteuse\" \"%s\"",
        input_filename,
        framerate,
        scale,
        output_filename
    );

    return system(command);
}


int main(int argc, char *argv[]) {
    if (argc < 3) {
        printf("Usage: gifmaker input.mp4 output.gif");
        return 1;
    }

    const char *input_filename = argv[1];
    const char *output_filename = argv[2];

    if (filename_is_unsafe(input_filename) || filename_is_unsafe(output_filename)) {
        fprintf(stderr, "Error: filename contains unsafe characters.\n");
        return 1;
    }

    int input_video_framerate = 0;
    if (get_input_video_framerate(input_filename, &input_video_framerate) != 0) {
        fprintf(stderr, "Failed getting input video framerate.\n");
        return 1;
    }

    if (generate_palette(input_filename, input_video_framerate, NULL) != 0) {
        fprintf(stderr, "Failure generating palette.\n");
        return 1;
    }

    if(generate_gif(input_filename, output_filename, input_video_framerate, NULL) != 0) {
        fprintf(stderr, "Failure generating gif.\n");
        return 1;
    }

    #ifdef _WIN32
        system("del palette.png");
    #else
        system("rm -f palette.png");
    #endif

    return 0;
}
