package net.esriclee.derix;

final class Engine {
    static { System.loadLibrary("derix"); }
    static synchronized native int load(byte[] data, int mask);
    static synchronized native void seek(int tick, int mask);
    static synchronized native int render(short[] samples, int divisor, int mask, int[] status);
}
