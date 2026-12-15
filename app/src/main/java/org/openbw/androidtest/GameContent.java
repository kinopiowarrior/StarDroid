package org.openbw.androidtest;

import java.io.*;
import java.nio.channels.FileChannel;
import java.util.*;

/** One local import operation installs the campaigns and their presentation. */
final class GameContent {
    interface Names { List<String> forMission(String id) throws IOException; }
    static String install(FileChannel input, File directory, boolean expansion,
                          Names names, MissionBundle.Progress progress) throws IOException {
        return install(input, directory, expansion, names, progress, false);
    }
    static String install(FileChannel input, File directory, boolean expansion,
                          Names names, MissionBundle.Progress progress, boolean strict) throws IOException {
        File stage = new File(directory, "content-import.tmp");
        int count = 0; List<String> problems = new ArrayList<String>();
        List<String> notes = new ArrayList<String>();
        boolean missingPresentation = false;
        try {
            for (Object[] item : CampaignCatalog.ALL) {
                int code = (Integer)item[0]; if (CampaignCatalog.expansion(code) != expansion) continue;
                String id = CampaignCatalog.id(code);
                try {
                    List<String> paths = names.forMission(id);
                    try (FileOutputStream out = new FileOutputStream(stage)) {
                        MissionBundle.export(input, paths, paths.get(0), out,
                            value -> progress.update(CampaignCatalog.title(code) + " · " + value));
                    }
                    try (FileInputStream bundle = new FileInputStream(stage)) {
                        CampaignData.copy(bundle, new File(directory, CampaignData.filename(id)));
                    }
                    count++;
                } catch (Exception e) {
                    if (strict && e instanceof MissionBundle.MissingContent) notes.add("Not present in this archive: " + CampaignCatalog.title(code) + ".");
                    else { if (strict) throw failure(CampaignCatalog.title(code), e); problems.add(CampaignCatalog.title(code) + ": " + e.getMessage()); }
                }
            }
            if (count == 0) throw new IOException("No campaign maps found. Choose the large " + (expansion ? "BroodWar.mpq" : "StarCraft.mpq") + " archive.");
            if (!expansion) {
                try {
                    InterfaceData.importArchive(input, directory, progress);
                    File target = new File(directory, InterfaceData.NAME);
                    if (!InterfaceData.hasCampaignPalette(target)) {
                        if (strict) notes.add("Campaign artwork is unavailable in this archive.");
                        else problems.add("Campaign artwork is unavailable in this archive.");
                    }
                } catch (Exception e) {
                    if (strict && e instanceof InterfaceData.PreserveExisting) notes.add(e.getMessage());
                    else if (strict && optionalMissing(e)) { notes.add("Interface files are not present in this archive; existing files were kept."); }
                    else { if (strict) throw failure("Interface", e); problems.add("Interface: " + e.getMessage()); }
                }
            }
            try {
                try (FileOutputStream out = new FileOutputStream(stage)) { MissionBundle.exportMusic(input, MusicData.names(), out, progress); }
                MusicData.install(stage, new File(directory, expansion ? "StarDroid-Music-BroodWar.zip" : MusicData.NAME));
            } catch (Exception e) {
                if (strict && optionalMissing(e)) { missingPresentation = true; notes.add("Music is not present in this archive; existing files were kept."); }
                else { if (strict) throw failure("Music", e); problems.add("Music: " + e.getMessage()); }
            }
            try {
                try (FileOutputStream out = new FileOutputStream(stage)) { MissionBundle.exportStory(input, StoryData.names(false), out, progress, false); }
                StoryData.install(stage, new File(directory, expansion ? "StarDroid-Story-BroodWar.zip" : StoryData.NAME), false);
            } catch (Exception e) {
                if (strict && optionalMissing(e)) { missingPresentation = true; notes.add("Mission openings are not present in this archive; existing files were kept."); }
                else { if (strict) throw failure("Mission openings", e); problems.add("Mission openings: " + e.getMessage()); }
            }
            {
                try {
                    try (FileOutputStream out = new FileOutputStream(stage)) { MissionBundle.exportStory(input, StoryData.names(true), out, progress, true); }
                    StoryData.install(stage, new File(directory, expansion ? StoryData.EXP_MOVIES : StoryData.MOVIES), true);
                } catch (Exception e) {
                    if (strict && optionalMissing(e)) { missingPresentation = true; notes.add("Movies are not present in this archive; existing files were kept."); }
                    else { if (strict) throw failure("Movies", e); problems.add("Movies: " + e.getMessage()); }
                }
            }
            if (strict && !problems.isEmpty()) throw new IOException(String.join("\n", problems));
            return (expansion ? "Brood War" : "StarCraft") + ": " + count + " maps imported."
                + (problems.isEmpty() ? (missingPresentation ? " Unavailable optional files were left unchanged." : " Music, mission openings and cinematics included.") : "\nNeeds attention:\n" + String.join("\n", problems))
                + (notes.isEmpty() ? "" : "\n" + String.join("\n", notes));
        } finally { stage.delete(); }
    }
    private static boolean optionalMissing(Exception error) {
        return error instanceof MissionBundle.MissingContent && ((MissionBundle.MissingContent) error).optional;
    }
    private static IOException failure(String component, Exception error) {
        if (error instanceof UncheckedIOException) return ((UncheckedIOException) error).getCause();
        return new IOException(component + ": " + error.getMessage(), error);
    }
}
