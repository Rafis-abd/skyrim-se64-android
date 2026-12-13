package com.plum.se64;
public class ImeOffsetTest {
    public static void main(String[] args) {
        assert Se64ImeOffset.pixels(true,960,420,48)==420;
        assert Se64ImeOffset.pixels(true,960,0,48)==48;
        assert Se64ImeOffset.pixels(false,960,420,48)==0;
        assert Se64ImeOffset.pixels(true,0,420,48)==0;
        assert Se64ImeOffset.pixels(true,960,0,0)==0;
        System.out.println("IME geometry PASS");
    }
}
