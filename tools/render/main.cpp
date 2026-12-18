// Captures PNG de la fenetre reelle d'ANODE (meme code que le plugin) + tests audio hors ligne
//   AnodeRender <dossier de sortie> [fichier.wav d'entree]
#include "PluginProcessor.h"
#define private public
#include "PluginEditor.h"
#undef private
#include <chrono>
#include <juce_audio_formats/juce_audio_formats.h>
using namespace juce;

static void pump (int n) { for (int i = 0; i < n; ++i) MessageManager::getInstance()->runDispatchLoopUntil (35); }

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const String out = argc > 1 ? argv[1] : ".";
    const double fs = 48000.0;
    const int block = 256;
    AnodeAudioProcessor proc;
    auto t0 = std::chrono::steady_clock::now();
    proc.prepareToPlay (fs, block);
    std::printf ("prepareToPlay : %.0f ms, latence %d echantillons\n",
                 std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count(), proc.getLatencySamples());

    // ---------------- audio : fichier d'entree (guitare DI) ou accord synthetique
    AudioBuffer<float> input;
    if (argc > 2)
    {
        AudioFormatManager fm; fm.registerBasicFormats();
        std::unique_ptr<AudioFormatReader> r (fm.createReaderFor (File (argv[2])));
        if (r != nullptr)
        {
            input.setSize (2, (int) std::min<juce::int64> (r->lengthInSamples, (juce::int64) (fs * 12)));
            r->read (&input, 0, input.getNumSamples(), 0, true, true);
        }
    }
    if (input.getNumSamples() == 0)
    {
        // corde pincee synthetique (Karplus-Strong) : accord de puissance en drop G sur 7 cordes
        input.setSize (2, (int) (fs * 6));
        input.clear();
        Random rnd (3);
        const double f0s[] = { 49.0, 73.4, 98.0 };
        for (int k = 0; k < 3; ++k)
        {
            const int N = (int) (fs / f0s[k]);
            std::vector<float> d ((size_t) N);
            for (auto& v : d) v = rnd.nextFloat() * 2.0f - 1.0f;
            int idx = 0;
            for (int i = 0; i < input.getNumSamples(); ++i)
            {
                const int nx = (idx + 1) % N;
                const float y = 0.4985f * (d[(size_t) idx] + d[(size_t) nx]);
                d[(size_t) idx] = y; idx = nx;
                const float env = i < (int) (fs * 2.5) ? 1.0f : 0.0f;
                input.addSample (0, i, 0.18f * y * env);
            }
        }
        input.copyFrom (1, 0, input, 0, 0, input.getNumSamples());
    }

    auto render = [&] (int preset, const String& name)
    {
        proc.applyFactoryPreset (preset);
        pump (2);
        AudioBuffer<float> buf (input);
        MidiBuffer m;
        double secs = 0.0; float peak = 0.0f; bool bad = false;
        for (int pos = 0; pos < buf.getNumSamples(); pos += block)
        {
            const int n = jmin (block, buf.getNumSamples() - pos);
            AudioBuffer<float> sub (buf.getArrayOfWritePointers(), 2, pos, n);
            const auto a = std::chrono::steady_clock::now();
            proc.processBlock (sub, m);
            secs += std::chrono::duration<double> (std::chrono::steady_clock::now() - a).count();
        }
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < buf.getNumSamples(); ++i)
            {
                const float v = buf.getSample (c, i);
                if (! std::isfinite (v)) bad = true;
                peak = jmax (peak, std::abs (v));
            }
        const double rms = buf.getRMSLevel (0, 0, buf.getNumSamples());
        std::printf ("%-28s CPU %.2f %% (temps reel)  crete %.2f  RMS %.1f dBFS %s\n", name.toRawUTF8(),
                     100.0 * secs / (buf.getNumSamples() / fs), peak, Decibels::gainToDecibels (rms), bad ? "NaN !" : "");
        File f (out + "/audio_" + name.replaceCharacter (' ', '_') + ".wav"); f.deleteFile();
        WavAudioFormat wav;
        std::unique_ptr<AudioFormatWriter> w (wav.createWriterFor (new FileOutputStream (f), fs, 2, 24, {}, 0));
        if (w) w->writeFromAudioSampleBuffer (buf, 0, buf.getNumSamples());
    };
    {
        File f (out + "/audio_input.wav"); f.deleteFile();
        WavAudioFormat wav;
        std::unique_ptr<AudioFormatWriter> w (wav.createWriterFor (new FileOutputStream (f), fs, 2, 24, {}, 0));
        if (w) w->writeFromAudioSampleBuffer (input, 0, input.getNumSamples());
    }
    for (int p = 0; p < AnodeAudioProcessor::getNumFactoryPresets(); ++p)
        render (p, String (p + 1).paddedLeft ('0', 2) + "_" + AnodeAudioProcessor::getFactoryPreset (p).name);

    // changement de lampe en cours de jeu (fondu enchaine) : recherche de clic
    {
        proc.applyFactoryPreset (0); pump (2);
        AudioBuffer<float> buf (input); MidiBuffer m;
        float maxJump = 0.0f; float prev = 0.0f;
        for (int pos = 0, b = 0; pos < buf.getNumSamples(); pos += block, ++b)
        {
            if (b % 40 == 20) { proc.apvts.getParameter ("tube")->setValueNotifyingHost ((float) ((b / 40) % 4) / 3.0f); }
            if (b % 60 == 30) { auto* t = proc.apvts.getParameter ("topology"); t->setValueNotifyingHost (t->getValue() > 0.5f ? 0.0f : 1.0f); }
            const int n = jmin (block, buf.getNumSamples() - pos);
            AudioBuffer<float> sub (buf.getArrayOfWritePointers(), 2, pos, n);
            proc.processBlock (sub, m);
            for (int i = 0; i < n; ++i) { const float v = sub.getSample (0, i); maxJump = jmax (maxJump, std::abs (v - prev)); prev = v; }
        }
        std::printf ("commutations en jeu : plus grand saut entre echantillons %.3f\n", maxJump);
        File f (out + "/audio_switching.wav"); f.deleteFile();
        WavAudioFormat wav;
        std::unique_ptr<AudioFormatWriter> w (wav.createWriterFor (new FileOutputStream (f), fs, 2, 24, {}, 0));
        if (w) w->writeFromAudioSampleBuffer (buf, 0, buf.getNumSamples());
    }

    // ---------------- niveaux du moteur selon l'intensite du jeu : AnodeRender <dossier> levels
    if (argc > 2 && String (argv[2]) == "levels")
    {
        for (int pr : { 0, 2, 4, 6, 8 })
        {
            std::printf ("preset %d %s\n", pr + 1, AnodeAudioProcessor::getFactoryPreset (pr).name);
            for (float amp : { 0.0f, 0.005f, 0.01f, 0.02f, 0.035f, 0.07f, 0.15f, 0.35f })
            {
                proc.applyFactoryPreset (pr); pump (2);
                AudioBuffer<float> b (2, block); MidiBuffer m;
                double g = 0, sw = 0, vu = 0; int cnt = 0;
                for (int k = 0; k < (int) (1.5 * fs / block); ++k)
                {
                    for (int s2 = 0; s2 < block; ++s2) { const float t = (float) ((k * block + s2) % (int) fs) / (float) fs;
                        b.setSample (0, s2, amp * std::exp (-2.5f * t) * std::sin ((float) (k * block + s2) * 0.0144f)); }
                    b.copyFrom (1, 0, b, 0, 0, block); proc.processBlock (b, m);
                    if (k > 40) { g += proc.plateGlow.load(); sw += proc.plateSwing.load(); vu += proc.vuLevel[0].load(); ++cnt; }
                }
                std::printf ("  amp %.3f  glow %.3f  swing %.3f  vuDb %.1f\n", amp, g / cnt, sw / cnt, 10 * std::log10 (vu / cnt + 1e-12) + 18);
            }
        }
        return 0;
    }

    // ---------------- reponse en frequence + taux de distorsion : AnodeRender <dossier> resp tube pp pent depth contour volume [amp]
    if (argc > 8 && String (argv[2]) == "resp")
    {
        proc.setParamValue ("tube", String (argv[3]).getFloatValue()); proc.setParamValue ("topology", String (argv[4]).getFloatValue());
        proc.setParamValue ("mode", String (argv[5]).getFloatValue()); proc.setParamValue ("depth", String (argv[6]).getFloatValue());
        proc.setParamValue ("contour", String (argv[7]).getFloatValue()); proc.setParamValue ("volume", String (argv[8]).getFloatValue());
        proc.setParamValue ("output", 0.0f); pump (2);
        const float amp = argc > 9 ? String (argv[9]).getFloatValue() : 0.05f;
        for (double f : { 40.0, 60.0, 80.0, 120.0, 200.0, 400.0, 800.0, 1600.0, 3200.0, 5000.0, 8000.0 })
        {
            AudioBuffer<float> b (2, block); MidiBuffer m; std::vector<float> o; int idx = 0;
            const int tot = (int) (0.8 * fs);
            for (int k = 0; k < tot / block; ++k)
            {
                for (int s2 = 0; s2 < block; ++s2, ++idx) { const float v = amp * (float) std::sin (2 * MathConstants<double>::pi * f * idx / fs); b.setSample (0, s2, v); b.setSample (1, s2, v); }
                proc.processBlock (b, m);
                for (int s2 = 0; s2 < block; ++s2) o.push_back (b.getSample (0, s2));
            }
            // fondamentale par projection sur sin/cos sur un nombre entier de periodes
            const int st = (int) o.size() / 2, per = (int) std::floor ((o.size() - st) * f / fs), len = (int) (per * fs / f);
            double sc = 0, cc = 0, tot2 = 0;
            for (int i = 0; i < len; ++i) { const double ph = 2 * MathConstants<double>::pi * f * (st + i) / fs; sc += o[(size_t) (st + i)] * std::sin (ph); cc += o[(size_t) (st + i)] * std::cos (ph); tot2 += (double) o[(size_t) (st + i)] * o[(size_t) (st + i)]; }
            const double a1 = 2.0 * std::sqrt (sc * sc + cc * cc) / len, rmsT = std::sqrt (tot2 / len), rmsF = a1 / std::sqrt (2.0);
            const double thd = std::sqrt (std::max (0.0, rmsT * rmsT - rmsF * rmsF)) / std::max (1e-9, rmsF);
            std::printf ("  %6.0f Hz  gain %6.1f dB  THD %5.1f %%\n", f, 20 * std::log10 (a1 / amp + 1e-12), 100 * thd);
        }
        return 0;
    }

    // ---------------- table d'alignement de niveau des lampes : AnodeRender <dossier> calib  (ecrit LevelComp.h)
    if (argc > 2 && String (argv[2]) == "calib")
    {
        AnodeAudioProcessor::useLevelComp = false; proc.prepareToPlay (fs, block);
        auto measure = [&] (int t, int pp, int pe, float vol, float amp)
        {
            proc.setParamValue ("tube", (float) t); proc.setParamValue ("topology", (float) pp); proc.setParamValue ("mode", (float) pe);
            proc.setParamValue ("depth", 5.0f); proc.setParamValue ("contour", 5.0f); proc.setParamValue ("volume", vol); proc.setParamValue ("output", 0.0f);
            pump (1);
            AudioBuffer<float> b (2, block); MidiBuffer m; double e = 0; int n = 0;
            for (int k = 0; k < (int) (2.0 * fs / block); ++k)
            {
                for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, input, 0, (k * block) % (input.getNumSamples() - block), block);
                b.applyGain (amp / 0.18f);
                proc.processBlock (b, m);
                if (k > (int) (0.6 * fs / block)) { for (int s2 = 0; s2 < block; ++s2) e += (double) b.getSample (0, s2) * b.getSample (0, s2); n += block; }
            }
            return 10.0 * std::log10 (e / n + 1e-12);
        };
        double lev[16][11];
        for (int t = 0; t < 4; ++t) for (int pp = 0; pp < 2; ++pp) for (int pe = 0; pe < 2; ++pe)
            for (int v = 0; v <= 10; ++v)
            {
                double acc = 0;
                for (float amp : { 0.02f, 0.07f, 0.25f }) acc += measure (t, pp, pe, (float) v, amp);
                lev[(t * 4 + pp * 2 + pe)][v] = acc / 3.0;
            }
        String txt = "#pragma once\n"
            "// Alignement de niveau des 16 configurations (lampe x Push-Pull/Single-Ended x Pentode/Triode), en dB, Volume 0..10.\n"
            "// Gain fixe applique en sortie de l'etage de puissance : la lampe recoit le meme signal, sature au meme moment\n"
            "// et garde sa compression ; seul le niveau de sortie est aligne sur l'EL34 de la meme topologie.\n"
            "// Table generee par : AnodeRender <dossier> calib   (index = tube * 4 + PP * 2 + pentode)\n"
            "namespace anode\n{\n    inline const float kLevelComp[16][11] =\n    {\n";
        for (int i = 0; i < 16; ++i)
        {
            const int ref = (4 + (i & 3));
            txt << "        {";
            for (int v = 0; v <= 10; ++v) txt << " " << String (lev[ref][v] - lev[i][v], 2) << "f" << (v < 10 ? "," : "");
            txt << " }" << (i < 15 ? "," : "") << "   // " << AnodeAudioProcessor::tubeNames()[i / 4] << ((i & 2) ? " PP" : " SE") << ((i & 1) ? " pentode" : " triode") << "\n";
        }
        txt << "    };\n}\n";
        File (out + "/LevelComp.h").replaceWithText (txt);
        std::printf ("%s", txt.toRawUTF8());
        return 0;
    }

    // ---------------- niveau de sortie par lampe a reglages identiques : AnodeRender <dossier> tubes
    if (argc > 2 && String (argv[2]) == "tubes")
    {
        for (int pp = 1; pp >= 0; --pp)
            for (int pe = 1; pe >= 0; --pe)
            {
                std::printf ("%s %s\n", pp ? "Push-Pull" : "Single-Ended", pe ? "Pentode" : "Triode");
                for (float vol : { 2.0f, 4.0f, 6.0f, 8.0f, 10.0f })
                    for (float amp : { 0.05f, 0.25f })
                    {
                        std::printf ("  vol %4.1f in %.2f :", vol, amp);
                        for (int t = 0; t < 4; ++t)
                        {
                            proc.setParamValue ("tube", (float) t); proc.setParamValue ("topology", (float) pp); proc.setParamValue ("mode", (float) pe);
                            proc.setParamValue ("depth", 5.0f); proc.setParamValue ("contour", 5.0f); proc.setParamValue ("volume", vol); proc.setParamValue ("output", 0.0f);
                            pump (2);
                            AudioBuffer<float> b (2, block); MidiBuffer m; double e = 0; int n = 0;
                            for (int k = 0; k < (int) (3.0 * fs / block); ++k)
                            {
                                const int base = k * block;
                                for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, input, 0, base % (input.getNumSamples() - block), block);
                                b.applyGain (amp / 0.18f);
                                proc.processBlock (b, m);
                                if (k > (int) (0.5 * fs / block)) { for (int s2 = 0; s2 < block; ++s2) e += (double) b.getSample (0, s2) * b.getSample (0, s2); n += block; }
                            }
                            std::printf ("  %s %6.1f dB", AnodeAudioProcessor::tubeNames()[t].toRawUTF8(), 10 * std::log10 (e / n + 1e-12));
                        }
                        std::printf ("\n");
                    }
            }
        return 0;
    }

    // ---------------- redimensionnement : capture juste apres setSize, avant que les caches soient refaits
    if (argc > 2 && String (argv[2]) == "resize")
    {
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        auto* aed = static_cast<AnodeAudioProcessorEditor*> (ed.get());
        pump (10);
        int i = 0;
        for (int h : { 600, 719, 840, 958, 650 })
        {
            aed->setScaledHeight (h);                                  // pas de pump : caches encore a l'ancienne taille
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            File f (out + "/resize_" + String (i++) + ".png"); f.deleteFile(); FileOutputStream os (f); PNGImageFormat().writeImageToStream (img, os);
        }
        std::printf ("resize : %d captures\n", i);
        return 0;
    }

    // ---------------- menus clic droit dessines hors ecran (meme LookAndFeel) : AnodeRender <dossier> menus
    if (argc > 2 && String (argv[2]) == "menus")
    {
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        auto* aed = static_cast<AnodeAudioProcessorEditor*> (ed.get());
        pump (3);
        auto& lnf = aed->menuLnf;
        auto render = [&] (const PopupMenu& m, const String& name, int hiIndex)
        {
            const float sc = 2.0f; const int bw = 7;
            int w = 220; std::vector<std::pair<const PopupMenu::Item*, int>> rows; int h = bw * 2;
            for (PopupMenu::MenuItemIterator it (m); it.next();)
            {
                auto& item = it.getItem(); int iw = 0, ih = 0;
                if (item.customComponent != nullptr) { item.customComponent->getIdealSize (iw, ih); }
                else if (item.isSectionHeader) { iw = 120; ih = 30; }
                else lnf.getIdealPopupMenuItemSize (item.text, item.isSeparator, -1, iw, ih);
                w = jmax (w, iw + 2 * bw); rows.push_back ({ &item, ih }); h += ih;
            }
            Image img (Image::ARGB, (int) (w * sc), (int) (h * sc), true);
            Graphics g (img); g.addTransform (AffineTransform::scale (sc));
            lnf.drawPopupMenuBackground (g, w, h);
            int y = bw, idx = 0;
            for (auto& [item, ih] : rows)
            {
                const Rectangle<int> area (bw, y, w - 2 * bw, ih);
                if (item->customComponent != nullptr)
                {
                    item->customComponent->setBounds (area);
                    Graphics::ScopedSaveState ss (g); g.setOrigin (area.getPosition());
                    item->customComponent->paintEntireComponent (g, false);
                }
                else if (item->isSectionHeader) lnf.drawPopupMenuSectionHeader (g, area, item->text);
                else lnf.drawPopupMenuItem (g, area, item->isSeparator, item->isEnabled, idx == hiIndex, item->isTicked, item->subMenu != nullptr,
                                            item->text, {}, item->image.get(), nullptr);
                y += ih; ++idx;
            }
            File f (out + "/" + name + ".png"); f.deleteFile(); FileOutputStream os (f); PNGImageFormat().writeImageToStream (img, os);
            std::printf ("%s (%d x %d)\n", f.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight());
        };
        auto main = aed->buildContextMenu (-1);
        render (main, "menu_main", -1);
        for (PopupMenu::MenuItemIterator it (main); it.next();)
            if (auto* sub = it.getItem().subMenu.get())
                render (*sub, "menu_sub_" + it.getItem().text.replaceCharacter (' ', '_'), -1);
        render (aed->buildContextMenu (2), "menu_volume", 2);
        render (aed->buildContextMenu (6), "menu_power", -1);
        return 0;
    }

    // ---------------- selecteur TUBE cranté : AnodeRender <dossier> selector (images a 30 i/s, changement toutes les 0,6 s)
    if (argc > 2 && String (argv[2]) == "selector")
    {
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        auto* aed = static_cast<AnodeAudioProcessorEditor*> (ed.get());
        aed->setScaledHeight (958); pump (8);
        const float u = 958.0f / 900.0f;
        const auto area = (Rectangle<float> (1190.03f - 125.0f, 681.41f - 140.0f, 250.0f, 235.0f) * u).getSmallestIntegerContainer();
        auto* tp = proc.apvts.getParameter ("tube");
        const int seq[] = { 0, 1, 2, 3, 2, 1, 0, 3, 0 };
        int frame = 0;
        for (int s : seq)
        {
            tp->setValueNotifyingHost ((float) s / 3.0f);
            for (int f = 0; f < 18; ++f, ++frame)
            {
                pump (1);
                auto img = ed->createComponentSnapshot (area, true, 1.0f);
                File fl (out + "/sel_" + String (frame).paddedLeft ('0', 4) + ".png"); fl.deleteFile();
                FileOutputStream os (fl); PNGImageFormat().writeImageToStream (img, os);
            }
        }
        std::printf ("selector : %d images\n", frame);
        return 0;
    }

    // ---------------- animations (images pour GIF) : AnodeRender <dossier> gif
    if (argc > 2 && String (argv[2]) == "gif")
    {
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        auto* aed = static_cast<AnodeAudioProcessorEditor*> (ed.get());
        // accords plaques (Karplus-Strong, drop G), rejoues toutes les « period » secondes
        auto strums = [&] (double seconds, double period, float amp, double stopAt)
        {
            AudioBuffer<float> b (2, (int) (seconds * fs)); b.clear();
            Random rnd (7);
            const double f0s[] = { 49.0, 73.4, 98.0, 146.8 };
            for (double t0 = 0.0; t0 < stopAt; t0 += period)
                for (int k = 0; k < 4; ++k)
                {
                    const int N = (int) (fs / f0s[k]);
                    std::vector<float> d ((size_t) N);
                    for (auto& v : d) v = rnd.nextFloat() * 2.0f - 1.0f;
                    int idx = 0;
                    const int start = (int) ((t0 + 0.012 * k) * fs), len = (int) (period * fs);
                    for (int i = start; i < jmin (b.getNumSamples(), start + len); ++i)
                    {
                        const int nx = (idx + 1) % N;
                        const float y = 0.4975f * (d[(size_t) idx] + d[(size_t) nx]);
                        d[(size_t) idx] = y; idx = nx;
                        b.addSample (0, i, amp * y);
                    }
                }
            b.copyFrom (1, 0, b, 0, 0, b.getNumSamples());
            return b;
        };
        auto run = [&] (const String& tag, AudioBuffer<float> sig, double fps, int height, Rectangle<float> unitsArea)
        {
            aed->setScaledHeight (height); pump (8);
            const float u = (float) height / 900.0f;
            const auto area = (unitsArea * u).getSmallestIntegerContainer();
            const int per = (int) (fs / fps);
            MidiBuffer m; int frame = 0;
            for (int pos = 0; pos + per <= sig.getNumSamples(); pos += per, ++frame)
            {
                for (int q = pos; q < pos + per; q += block)
                {
                    const int n = jmin (block, pos + per - q);
                    AudioBuffer<float> sub (sig.getArrayOfWritePointers(), 2, q, n);
                    proc.processBlock (sub, m);
                }
                pump ((int) std::round (30.0 / fps));               // le timer de l'interface avance au meme rythme
                if (frame % 8 == 0) std::printf ("  t %.2f s  glow %.3f  swing %.3f  heat %.3f  vu %.4f\n", pos / fs,
                                                  proc.plateGlow.load(), proc.plateSwing.load(), proc.plateHeat.load(), proc.vuLevel[0].load());
                auto img = ed->createComponentSnapshot (area, true, 1.0f);
                File f (out + "/" + tag + String (frame).paddedLeft ('0', 4) + ".png"); f.deleteFile();
                FileOutputStream os (f); PNGImageFormat().writeImageToStream (img, os);
            }
            std::printf ("%s : %d images\n", tag.toRawUTF8(), frame);
        };
        proc.applyFactoryPreset (0); proc.setParamValue ("volume", 6.0f); pump (4);
        // VU : jeu normal, accords toutes les 1,4 s puis silence (retour en butee)
        run ("gif_vu_", strums (7.0, 1.4, 0.10f, 5.0), 30.0, 958, { 228.0f, 568.0f, 444.0f, 228.0f });
        // lampes : silence, jeu doux, moyen, fort, puis silence (crescendo) ; Volume 6
        {
            AudioBuffer<float> seq (2, (int) (15.0 * fs)); seq.clear();
            auto add = [&] (double at, double len, float amp)
            {
                auto b = strums (len, 1.5, amp, len - 0.1);
                for (int c = 0; c < 2; ++c) seq.addFrom (c, (int) (at * fs), b, c, 0, jmin (b.getNumSamples(), seq.getNumSamples() - (int) (at * fs)));
            };
            add (1.5, 3.0, 0.03f); add (4.5, 3.0, 0.10f); add (7.5, 4.0, 0.35f);
            run ("gif_tubes_", seq, 12.0, 719, { 176.0f, 57.0f, 1014.0f, 480.0f });
        }
        return 0;
    }

    // ---------------- captures de la fenetre
    std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
    auto* aed = static_cast<AnodeAudioProcessorEditor*> (ed.get());
    std::printf ("taille par defaut : %d x %d\n", ed->getWidth(), ed->getHeight());
    auto feed = [&] (float amp, double seconds, float freq = 0.0144f)
    {
        AudioBuffer<float> b (2, block); MidiBuffer m;
        const int nb = jmax (1, (int) (seconds * fs / block));
        for (int k = 0; k < nb; ++k)
        {
            for (int s2 = 0; s2 < block; ++s2) b.setSample (0, s2, amp * std::sin ((float) (k * block + s2) * freq));
            b.copyFrom (1, 0, b, 0, 0, block); proc.processBlock (b, m);
            if (k % 16 == 0) pump (1);
        }
    };
    auto shot = [&] (const String& name, int preset, int height, std::function<void()> tweak)
    {
        aed->setScaledHeight (height);
        if (preset >= 0) proc.applyFactoryPreset (preset);
        pump (8);
        if (tweak) tweak();
        pump (12);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1800.0f / (float) height);
        File f (out + "/" + name + ".png"); f.deleteFile();
        FileOutputStream os (f); PNGImageFormat().writeImageToStream (img, os);
        std::printf ("%s (%d x %d)\n", f.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight());
    };
    const int H = 1350;                       // taille maximale : captures nettes (fond et vectoriel a cette resolution)
    shot ("anode_idle", 0, H, [&] { feed (0.0f, 1.5); });
    shot ("anode_rest", -1, H, [&] { feed (0.0f, 4.0); });
    shot ("anode_levers_up", -1, H, [&] { proc.setParamValue ("topology", 0.0f); proc.setParamValue ("mode", 0.0f); });                                // 4 s sans reglage : barre masquee                                   // au repos : aiguilles en butee
    shot ("anode_play", 0, H, [&] { feed (0.035f, 1.5); });                                  // jeu normal
    shot ("anode_status", 0, 958, [&] { proc.setParamValue ("volume", 7.6f); feed (0.12f, 0.8); });
    shot ("anode_hot", 6, H, [&]                                                            // 8 s de jeu tres pousse
    {
        proc.setParamValue ("volume", 10.0f);
        feed (0.5f, 8.0);
    });
    shot ("anode_off", 0, H, [&] { proc.setParamValue ("power", 0.0f); feed (0.12f, 4.0); });   // Power coupe : lampes refroidies
    shot ("anode_warmup", 0, H, [&] { proc.setParamValue ("power", 1.0f); feed (0.0f, 0.5); }); // rallumage : filaments qui chauffent
    // bypass : le signal ressort tel quel (au retard de latence pres)
    {
        proc.setParamValue ("power", 0.0f); pump (2);
        AudioBuffer<float> b (2, block); MidiBuffer m; double err = 0.0, ref = 0.0;
        std::vector<float> hist;
        for (int k = 0; k < 200; ++k)
        {
            for (int s2 = 0; s2 < block; ++s2) { const float v = 0.2f * std::sin ((float) (k * block + s2) * 0.031f); b.setSample (0, s2, v); hist.push_back (v); }
            b.copyFrom (1, 0, b, 0, 0, block); proc.processBlock (b, m);
            if (k > 20)
                for (int s2 = 0; s2 < block; ++s2)
                {
                    const int idx = k * block + s2 - proc.getLatencySamples();
                    const double d = b.getSample (0, s2) - hist[(size_t) idx];
                    err += d * d; ref += (double) hist[(size_t) idx] * hist[(size_t) idx];
                }
        }
        std::printf ("bypass : ecart %.1f dB sous le signal\n", 10.0 * std::log10 (err / ref + 1e-30));
        proc.setParamValue ("power", 1.0f);
    }
    return 0;
}
