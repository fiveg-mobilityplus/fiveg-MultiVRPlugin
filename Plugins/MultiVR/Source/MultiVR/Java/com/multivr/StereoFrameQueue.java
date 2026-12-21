package com.multivr;

import java.nio.ByteBuffer;
import java.util.ArrayDeque;
import java.util.ArrayList;

// Android-independent so pairing, buffer ownership and overload can be tested on the JVM.
final class StereoFrameQueue {
    static final long MAX_DELTA_NS = 60_000_000L;
    private static final int CAPACITY = 3;

    static final class Frame {
        final ByteBuffer pixels;
        final int width, height, eye;
        final long timestamp, arrival;
        Frame(ByteBuffer pixels, int width, int height, int eye, long timestamp, long arrival) {
            this.pixels = pixels;
            this.width = width;
            this.height = height;
            this.eye = eye;
            this.timestamp = timestamp;
            this.arrival = arrival;
        }
    }

    private final ArrayList<Frame> left = new ArrayList<>();
    private final ArrayList<Frame> right = new ArrayList<>();
    private final ArrayDeque<ByteBuffer> free = new ArrayDeque<>();
    private boolean closed;
    private long dropped;
    private final long[] waitingSince = new long[2];

    synchronized void offer(ByteBuffer source, int rowStride, int pixelStride,
                            int width, int height, int eye, long timestamp, long arrival) {
        if (closed) return;
        ArrayList<Frame> queue = eye == 0 ? left : right;
        if (queue.isEmpty()) waitingSince[eye] = arrival;
        if (queue.size() == CAPACITY) discard(queue.remove(0));
        ByteBuffer pixels = free.pollFirst();
        if (pixels == null || pixels.capacity() != width * height)
            pixels = ByteBuffer.allocateDirect(width * height);
        pixels.clear();
        ByteBuffer input = source.duplicate();
        int origin = input.position();
        for (int row = 0; row < height; row++) {
            int start = origin + row * rowStride;
            if (pixelStride == 1) {
                input.limit(source.limit());
                input.position(start);
                input.limit(start + width);
                pixels.put(input);
            } else {
                for (int col = 0; col < width; col++) pixels.put(input.get(start + col * pixelStride));
            }
        }
        pixels.flip();
        queue.add(new Frame(pixels, width, height, eye, timestamp, arrival));
    }

    synchronized Frame[] poll(long now) {
        if (closed) return null;
        Frame bestLeft = null, bestRight = null;
        long bestDelta = MAX_DELTA_NS;
        // Prefer the nearest timestamps; equal deltas prefer the newer pair.
        for (Frame l : left) for (Frame r : right) {
            long delta = Math.abs(l.timestamp - r.timestamp);
            if (delta < MAX_DELTA_NS && delta <= bestDelta) {
                bestDelta = delta;
                bestLeft = l;
                bestRight = r;
            }
        }
        if (bestLeft != null) {
            consumeThrough(left, bestLeft);
            consumeThrough(right, bestRight);
            return new Frame[] { bestLeft, bestRight };
        }
        // A missing camera must not stop single-eye tracking indefinitely.
        Frame oldest = left.isEmpty() ? null : left.get(0);
        if (!right.isEmpty() && (oldest == null || waitingSince[1] < waitingSince[0]))
            oldest = right.get(0);
        if (oldest == null || now - waitingSince[oldest.eye] < MAX_DELTA_NS) return null;
        ArrayList<Frame> queue = oldest.eye == 0 ? left : right;
        Frame newest = queue.get(queue.size() - 1);
        consumeThrough(queue, newest);
        return new Frame[] { newest };
    }

    private void consumeThrough(ArrayList<Frame> queue, Frame selected) {
        while (queue.get(0) != selected) discard(queue.remove(0));
        queue.remove(0);
        if (!queue.isEmpty()) waitingSince[selected.eye] = queue.get(0).arrival;
    }

    private void discard(Frame frame) {
        dropped++;
        recycle(frame);
    }

    synchronized void recycle(Frame frame) {
        if (!closed && free.size() < 8) free.addLast(frame.pixels);
    }

    synchronized long dropped() { return dropped; }

    synchronized void close() {
        closed = true;
        left.clear();
        right.clear();
        free.clear();
    }
}
