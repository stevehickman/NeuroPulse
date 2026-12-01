// Asks for the recovery code or passphrase a file is sealed under (REQ-SW03-18 (d), OI-PRIV-79). Saving offers a new
// recovery code, shown once, or a passphrase the person chooses; opening asks for whichever the file's header names.
//
// What the person types is a browser string the page cannot clear; from the moment it is handed over it is bytes
// (bundleKey.ts), and every secret this dialog holds or receives is overwritten (`fill(0)`) as soon as the seal or the
// open is done, or the dialog is closed (SWR-MG-32 (a)). The typed text is dropped from state at the same point.

import { useEffect, useRef, useState } from 'react';
import { newRecoveryCode, passphraseSecret, recoveryCodeSecret, type BundleKeyMethod, type SecretResult } from '../../../../common/lib/bundleKey';
import type { OpenFailure } from '../lib/sealedFile';
import { t } from '../../../../common/lib/i18n';

type SealProps = {
  mode: 'seal';
  /** Seal and save with this secret. The dialog overwrites the secret after this returns. */
  onSeal: (secret: Uint8Array, method: BundleKeyMethod) => void;
  onClose: () => void;
};

type OpenProps = {
  mode: 'open';
  method: BundleKeyMethod;
  /** Open with this secret: null when it opened, else why not. The dialog overwrites the secret after this returns. */
  onOpen: (secret: Uint8Array) => OpenFailure | null;
  onClose: () => void;
};

const OPEN_FAILURE_KEY: Record<OpenFailure, string> = {
  authentication_failed: 'WEB_SEALED_WRONG_SECRET',
  malformed: 'WEB_SEALED_UNREADABLE',
  wrong_file: 'WEB_SEALED_WRONG_FILE',
  newer_version: 'WEB_SEALED_NEWER_VERSION',
};

function secretProblem(r: SecretResult): string | null {
  if (r.ok) return null;
  if (r.reason === 'too_short') return t('WEB_SEALED_PASSPHRASE_TOO_SHORT', { 0: String(r.minChars ?? '') });
  if (r.reason === 'bad_checksum') return t('WEB_SEALED_CODE_BAD_CHECKSUM');
  return t('WEB_SEALED_CODE_MALFORMED');
}

/** Run `work` after the "working" line has painted: the key derivation holds the page for a moment. */
function afterPaint(work: () => void) {
  setTimeout(work, 0);
}

export function SealDialog(props: SealProps | OpenProps) {
  const [method, setMethod] = useState<BundleKeyMethod | null>(props.mode === 'open' ? props.method : null);
  const [codeText, setCodeText] = useState<string | null>(null);
  const [typed, setTyped] = useState('');
  const [again, setAgain] = useState('');
  const [problem, setProblem] = useState<string | null>(null);
  const [working, setWorking] = useState(false);
  // A new recovery code's secret, held until the file is sealed or the dialog closes.
  const codeSecret = useRef<Uint8Array | null>(null);

  const wipeCode = () => {
    codeSecret.current?.fill(0);
    codeSecret.current = null;
  };
  useEffect(() => wipeCode, []);

  function close() {
    wipeCode();
    setTyped('');
    setAgain('');
    props.onClose();
  }

  function choose(m: BundleKeyMethod) {
    wipeCode();
    setProblem(null);
    setMethod(m);
    if (m === 'recoveryCode') {
      const code = newRecoveryCode();
      codeSecret.current = code.secret;
      setCodeText(code.text);
    } else {
      setCodeText(null);
    }
  }

  function seal() {
    if (props.mode !== 'seal' || method === null) return;
    let secret: Uint8Array;
    if (method === 'recoveryCode') {
      if (!codeSecret.current) return;
      secret = codeSecret.current;
    } else {
      if (typed !== again) {
        setProblem(t('WEB_SEALED_PASSPHRASE_MISMATCH'));
        return;
      }
      const r = passphraseSecret(typed);
      if (!r.ok) {
        setProblem(secretProblem(r));
        return;
      }
      secret = r.secret;
    }
    setWorking(true);
    afterPaint(() => {
      try {
        props.onSeal(secret, method);
      } finally {
        secret.fill(0);
        codeSecret.current = null;
        setWorking(false);
        close();
      }
    });
  }

  function open() {
    if (props.mode !== 'open') return;
    const r = props.method === 'recoveryCode' ? recoveryCodeSecret(typed) : passphraseSecret(typed);
    if (!r.ok) {
      setProblem(secretProblem(r));
      return;
    }
    const secret = r.secret;
    setWorking(true);
    afterPaint(() => {
      let failure: OpenFailure | null;
      try {
        failure = props.onOpen(secret);
      } finally {
        secret.fill(0);
        setWorking(false);
      }
      if (failure === null) close();
      else {
        setTyped('');
        setProblem(t(OPEN_FAILURE_KEY[failure]));
      }
    });
  }

  const passphraseFields = (confirm: boolean) => (
    <>
      <label className="seal-field">
        <span>{props.mode === 'open' && props.method === 'recoveryCode' ? t('WEB_SEALED_CODE_LABEL') : t('WEB_SEALED_PASSPHRASE_LABEL')}</span>
        <input
          type={props.mode === 'open' && props.method === 'recoveryCode' ? 'text' : 'password'}
          autoComplete="off"
          spellCheck={false}
          value={typed}
          onChange={(e) => { setTyped(e.target.value); setProblem(null); }}
          data-testid="seal-secret"
        />
      </label>
      {confirm && (
        <label className="seal-field">
          <span>{t('WEB_SEALED_PASSPHRASE_CONFIRM_LABEL')}</span>
          <input type="password" autoComplete="off" value={again} onChange={(e) => { setAgain(e.target.value); setProblem(null); }} data-testid="seal-secret-again" />
        </label>
      )}
    </>
  );

  return (
    <div className="modal-overlay" onClick={close}>
      <div className="modal confirm-dialog" role="dialog" aria-modal="true" onClick={(e) => e.stopPropagation()}>
        <div className="modal-header">
          <span className="modal-title">{props.mode === 'seal' ? t('WEB_SEALED_SAVE_TITLE') : t('WEB_SEALED_OPEN_TITLE')}</span>
          <button className="modal-close" onClick={close}>×</button>
        </div>
        <div className="modal-body seal-body">
          {props.mode === 'seal' ? (
            <>
              <p>{t('WEB_SEALED_SAVE_INTRO')}</p>
              <div className="seal-methods">
                <button className={`btn ${method === 'recoveryCode' ? 'btn-primary' : 'btn-secondary'}`} onClick={() => choose('recoveryCode')} data-testid="seal-method-code">
                  {t('WEB_SEALED_METHOD_CODE')}
                </button>
                <button className={`btn ${method === 'passphrase' ? 'btn-primary' : 'btn-secondary'}`} onClick={() => choose('passphrase')} data-testid="seal-method-passphrase">
                  {t('WEB_SEALED_METHOD_PASSPHRASE')}
                </button>
              </div>
              {method === 'recoveryCode' && codeText && (
                <>
                  <p>{t('WEB_SEALED_CODE_BODY')}</p>
                  <code className="seal-code" data-testid="seal-code">{codeText}</code>
                </>
              )}
              {method === 'passphrase' && passphraseFields(true)}
            </>
          ) : (
            <>
              <p>{props.method === 'recoveryCode' ? t('WEB_SEALED_OPEN_CODE_INTRO') : t('WEB_SEALED_OPEN_PASSPHRASE_INTRO')}</p>
              {passphraseFields(false)}
            </>
          )}
          {problem && <p className="seal-problem" role="alert">{problem}</p>}
          {working && <p role="status">{t('WEB_SEALED_WORKING')}</p>}
        </div>
        <div className="modal-footer">
          <button className="btn btn-secondary" onClick={close} disabled={working}>{t('COMMON_CANCEL')}</button>
          {props.mode === 'seal' ? (
            <button className="btn btn-primary" onClick={seal} disabled={working || method === null} data-testid="seal-confirm">{t('WEB_SEALED_SAVE_BUTTON')}</button>
          ) : (
            <button className="btn btn-primary" onClick={open} disabled={working || typed === ''} data-testid="seal-confirm">{t('WEB_SEALED_OPEN_BUTTON')}</button>
          )}
        </div>
      </div>
    </div>
  );
}
