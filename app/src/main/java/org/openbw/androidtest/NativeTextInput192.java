package org.openbw.androidtest;

import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.os.Build;
import android.text.Editable;
import android.text.Selection;
import android.text.TextUtils;
import android.view.KeyEvent;
import android.view.View;
import android.view.inputmethod.BaseInputConnection;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.ExtractedText;
import android.view.inputmethod.ExtractedTextRequest;
import android.view.inputmethod.InputMethodManager;
import java.util.function.BooleanSupplier;

/** The game draws its own fields, but exposes a complete ordinary text editor to every IME. */
final class NativeTextInput192 extends BaseInputConnection {
  private final View view;
  private final Editable text;
  private final int limit, action;
  private final BooleanSupplier current;
  private final Runnable publish, submit;
  private boolean closed, dirty;
  private int batches, monitorToken;
  private boolean monitoring;
  private final EditorState198.History history;

  EditorState198 snapshot() {
    int caret=Selection.getSelectionEnd(text), from=getComposingSpanStart(text), to=getComposingSpanEnd(text);
    int clauseStart=-1, clauseEnd=-1;
    if(from>=0 && to>from) {
      int at=Math.max(from,Math.min(caret,to-1));
      for(int p=from;p<to;) {
        int end=text.nextSpanTransition(p,to,android.text.style.CharacterStyle.class);
        if(at<end) {
          if(p>from || end<to) {clauseStart=p;clauseEnd=end;}
          break;
        }
        p=end;
      }
    }
    return new EditorState198(text.toString(),Selection.getSelectionStart(text),caret,from,to,clauseStart,clauseEnd);
  }

  private boolean historyMove(boolean forward) {
    EditorState198 state=history.move(snapshot(),forward);
    if(state==null)return false;
    removeComposingSpans(text);
    text.replace(0,text.length(),state.value);
    Selection.setSelection(text,state.anchor,state.caret);
    changed();return true;
  }

  private void edited(EditorState198 before,boolean composing) {
    changed();history.edit(before,snapshot(),composing);
  }

  NativeTextInput192(View view, Editable text, int limit, boolean name,
      BooleanSupplier current, Runnable publish, Runnable submit, EditorState198.History history, EditorInfo info) {
    super(view, true);
    this.view=view;this.history=history;this.text=text;this.limit=limit;this.current=current;
    this.publish=publish;this.submit=submit;action=name?EditorInfo.IME_ACTION_DONE:EditorInfo.IME_ACTION_SEND;
    if(Selection.getSelectionStart(text)<0||Selection.getSelectionEnd(text)<0)Selection.setSelection(text,text.length());
    info.inputType=android.text.InputType.TYPE_CLASS_TEXT | (name
        ? android.text.InputType.TYPE_TEXT_VARIATION_PERSON_NAME | android.text.InputType.TYPE_TEXT_FLAG_CAP_WORDS
        : android.text.InputType.TYPE_TEXT_FLAG_CAP_SENTENCES);
    info.imeOptions=action|EditorInfo.IME_FLAG_NO_EXTRACT_UI|EditorInfo.IME_FLAG_NO_FULLSCREEN;
    info.packageName=view.getContext().getPackageName();info.fieldId=name?19201:19202;info.fieldName=name?"player-name":"chat";
    info.initialSelStart=Selection.getSelectionStart(text);info.initialSelEnd=Selection.getSelectionEnd(text);
    info.initialCapsMode=TextUtils.getCapsMode(text,Math.min(info.initialSelStart,info.initialSelEnd),info.inputType);
    if(Build.VERSION.SDK_INT>=30)info.setInitialSurroundingText(text);
  }
  boolean active(){return !closed&&current.getAsBoolean();}
  @Override public Editable getEditable(){return active()?text:null;}
  @Override public boolean beginBatchEdit(){if(!active())return false;batches++;return true;}
  @Override public boolean endBatchEdit(){if(!active()||batches==0)return false;if(--batches==0&&dirty)notifyChanged();return batches>0;}
  private void changed(){
    if(!active())return;
    if(text.length()>limit){int end=limit;if(end>0&&Character.isHighSurrogate(text.charAt(end-1))&&Character.isLowSurrogate(text.charAt(end)))end--;text.delete(end,text.length());}
    int start=Math.max(0,Math.min(text.length(),Selection.getSelectionStart(text)));
    int end=Math.max(0,Math.min(text.length(),Selection.getSelectionEnd(text)));
    Selection.setSelection(text,EditorState198.boundary(text,start,start>end),EditorState198.boundary(text,end,end>start));dirty=true;if(batches==0)notifyChanged();
  }
  private void notifyChanged(){
    if(!active())return;dirty=false;publish.run();
    InputMethodManager ime=view.getContext().getSystemService(InputMethodManager.class);
    if(ime!=null){
      ime.updateSelection(view,Selection.getSelectionStart(text),Selection.getSelectionEnd(text),getComposingSpanStart(text),getComposingSpanEnd(text));
      if(monitoring)ime.updateExtractedText(view,monitorToken,extracted());
    }
  }
  private static CharSequence validInput(CharSequence input) {
    android.text.SpannableStringBuilder clean=null;
    for(int p=0;p<input.length();p++){
      char ch=input.charAt(p);
      if(!Character.isSurrogate(ch))continue;
      if(Character.isHighSurrogate(ch) && p+1<input.length() && Character.isLowSurrogate(input.charAt(p+1))) {p++;continue;}
      if(clean==null)clean=new android.text.SpannableStringBuilder(input);
      clean.replace(p,p+1,"\ufffd");
    }
    return clean==null?input:clean;
  }

  @Override public boolean commitText(CharSequence value,int cursor){if(!active())return false;EditorState198 was=snapshot();boolean ok=super.commitText(validInput(value),cursor);edited(was,false);return ok;}
  @Override public boolean setComposingText(CharSequence value,int cursor){if(!active())return false;EditorState198 was=snapshot();boolean ok=super.setComposingText(validInput(value),cursor);edited(was,true);return ok;}
  @Override public boolean setComposingRegion(int start,int end){if(!active())return false;boolean ok=super.setComposingRegion(EditorState198.boundary(text,Math.min(start,end),false),EditorState198.boundary(text,Math.max(start,end),true));changed();return ok;}
  @Override public boolean finishComposingText(){if(!active())return false;EditorState198 was=snapshot();boolean ok=super.finishComposingText();edited(was,false);return ok;}
  @Override public boolean setSelection(int start,int end){if(!active()||start<0||end<0||start>text.length()||end>text.length())return false;boolean ok=super.setSelection(EditorState198.boundary(text,start,start>end),EditorState198.boundary(text,end,end>start));changed();return ok;}
  @Override public boolean deleteSurroundingText(int before,int after){if(!active()||before<0||after<0)return false;EditorState198 was=snapshot();
    int low=Math.min(was.anchor,was.caret),high=Math.max(was.anchor,was.caret);
    if(was.compositionStart>=0){low=Math.min(low,was.compositionStart);high=Math.max(high,was.compositionEnd);}
    int left=EditorState198.boundary(text,low-Math.min(low,before),false);
    int right=EditorState198.boundary(text,high+Math.min(text.length()-high,after),true);
    boolean ok=super.deleteSurroundingText(low-left,right-high);edited(was,false);return ok;}
  @Override public boolean deleteSurroundingTextInCodePoints(int before,int after){if(!active()||before<0||after<0)return false;EditorState198 was=snapshot();boolean ok=super.deleteSurroundingTextInCodePoints(before,after);edited(was,false);return ok;}
  private ExtractedText extracted(){
    ExtractedText value=new ExtractedText();value.text=text.toString();value.startOffset=0;
    value.partialStartOffset=value.partialEndOffset=-1;value.selectionStart=Selection.getSelectionStart(text);value.selectionEnd=Selection.getSelectionEnd(text);
    value.flags=ExtractedText.FLAG_SINGLE_LINE;return value;
  }
  @Override public ExtractedText getExtractedText(ExtractedTextRequest request,int flags){
    if(!active())return null;
    if(request!=null&&(flags&GET_EXTRACTED_TEXT_MONITOR)!=0){monitoring=true;monitorToken=request.token;}
    return extracted();
  }
  @Override public boolean performEditorAction(int requested){
    if(!active())return false;
    if(requested==action||requested==EditorInfo.IME_NULL){finishComposingText();if(dirty)notifyChanged();submit.run();return true;}
    return false;
  }
  @Override public boolean sendKeyEvent(KeyEvent event){
    if(!active())return false;
    if(event.getAction()==KeyEvent.ACTION_UP)return true;
    if(event.getAction()==KeyEvent.ACTION_MULTIPLE&&event.getCharacters()!=null)return commitText(event.getCharacters(),1);
    if(event.getAction()!=KeyEvent.ACTION_DOWN)return false;
    int key=event.getKeyCode();
    if(event.isCtrlPressed() && (key==KeyEvent.KEYCODE_Z || key==KeyEvent.KEYCODE_Y))
      return historyMove(key==KeyEvent.KEYCODE_Y || event.isShiftPressed());
    if(key==KeyEvent.KEYCODE_ENTER||key==KeyEvent.KEYCODE_NUMPAD_ENTER)return performEditorAction(action);
    int start=Selection.getSelectionStart(text),end=Selection.getSelectionEnd(text),low=Math.min(start,end),high=Math.max(start,end);
    if(key==KeyEvent.KEYCODE_DEL||key==KeyEvent.KEYCODE_FORWARD_DEL){
      if(low!=high){EditorState198 was=snapshot();text.delete(low,high);Selection.setSelection(text,low);edited(was,false);return true;}
      return deleteSurroundingTextInCodePoints(key==KeyEvent.KEYCODE_DEL?1:0,key==KeyEvent.KEYCODE_FORWARD_DEL?1:0);
    }
    if(key==KeyEvent.KEYCODE_DPAD_LEFT||key==KeyEvent.KEYCODE_DPAD_RIGHT||key==KeyEvent.KEYCODE_MOVE_HOME||key==KeyEvent.KEYCODE_MOVE_END){
      int at=key==KeyEvent.KEYCODE_MOVE_HOME?0:key==KeyEvent.KEYCODE_MOVE_END?text.length():end;
      if(key==KeyEvent.KEYCODE_DPAD_LEFT)at=low!=high&&!event.isShiftPressed()?low:end>0?Character.offsetByCodePoints(text,end,-1):0;
      if(key==KeyEvent.KEYCODE_DPAD_RIGHT)at=low!=high&&!event.isShiftPressed()?high:end<text.length()?Character.offsetByCodePoints(text,end,1):text.length();
      return setSelection(event.isShiftPressed()?start:at,at);
    }
    int codePoint=event.getUnicodeChar();
    if(codePoint>=32&&Character.isValidCodePoint(codePoint)&&!Character.isISOControl(codePoint))return commitText(new String(Character.toChars(codePoint)),1);
    return false;
  }
  @Override public boolean performContextMenuAction(int id){
    if(!active())return false;
    int low=Math.min(Selection.getSelectionStart(text),Selection.getSelectionEnd(text)),high=Math.max(Selection.getSelectionStart(text),Selection.getSelectionEnd(text));
    if(id==android.R.id.undo || id==android.R.id.redo)return historyMove(id==android.R.id.redo);
    if(id==android.R.id.selectAll)return setSelection(0,text.length());
    ClipboardManager clipboard=(ClipboardManager)view.getContext().getSystemService(Context.CLIPBOARD_SERVICE);
    if(clipboard==null)return false;
    if(id==android.R.id.copy||id==android.R.id.cut){if(low==high)return false;clipboard.setPrimaryClip(ClipData.newPlainText("",text.subSequence(low,high)));if(id==android.R.id.cut){EditorState198 was=snapshot();text.delete(low,high);Selection.setSelection(text,low);edited(was,false);}return true;}
    if(id==android.R.id.paste||id==android.R.id.pasteAsPlainText){ClipData clip=clipboard.getPrimaryClip();if(clip==null||clip.getItemCount()==0)return false;CharSequence value=clip.getItemAt(0).coerceToText(view.getContext());return value!=null&&commitText(value,1);}
    return false;
  }
  @Override public void closeConnection(){if(closed)return;finishComposingText();closed=true;monitoring=false;batches=0;super.closeConnection();}
}
