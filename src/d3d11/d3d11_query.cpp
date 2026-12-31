// Changed for Paneport on 2026-12-31: the queries of stream output.
#include "d3d11_query.hpp"
#include "dxmt_occlusion_query.hpp"

namespace dxmt {

class OcclusionQuery : public MTLD3DQueryBase<MTLD3D11OcclusionQuery> {
  using MTLD3DQueryBase<MTLD3D11OcclusionQuery>::MTLD3DQueryBase;

  QueryState state_ = QueryState::Signaled;

  Rc<VisibilityResultQuery> query_ = new VisibilityResultQuery();
  uint64_t accumulated_value_ = 0;

  virtual UINT STDMETHODCALLTYPE
  GetDataSize() override {
    return desc_.Query == D3D11_QUERY_OCCLUSION_PREDICATE ? sizeof(BOOL) : sizeof(UINT64);
  };

  virtual HRESULT
  GetData(void *data) override {
    if (state_ == QueryState::Building) {
      return DXGI_ERROR_INVALID_CALL;
    }
    if (state_ == QueryState::Signaled || query_->getValue(&accumulated_value_)) {
      if (desc_.Query == D3D11_QUERY_OCCLUSION_PREDICATE) {
        *((BOOL *)data) = accumulated_value_ != 0;
      } else {
        *((uint64_t *)data) = accumulated_value_;
      }
      query_ = new VisibilityResultQuery();
      state_ = QueryState::Signaled;
      return S_OK;
    }
    return S_FALSE;
  }

  virtual VisibilityResultQuery *
  Begin() override {
    if (state_ == QueryState::Signaled) {
      state_ = QueryState::Building;
      return query_.ptr();
    }
    if (state_ == QueryState::Issued) {
      // discard previous issued query
      state_ = QueryState::Building;
      query_ = new VisibilityResultQuery();
      return query_.ptr();
    }
    // FIXME: it's effectively ignoring  Begin() after Begin()
    return nullptr;
  };

  virtual VisibilityResultQuery *
  End() override {
    if (state_ == QueryState::Signaled) {
      // ignore  a single End()
      accumulated_value_ = 0;
      return nullptr;
    }
    if (state_ == QueryState::Issued) {
      // FIXME: it's effectively ignoring End() after End()
      return nullptr;
    }
    state_ = QueryState::Issued;
    return query_.ptr();
  };

  virtual void DoDeferredQuery(VisibilityResultQuery *deferred_query) override{
    accumulated_value_ = 0;
    state_ = QueryState::Issued;
    query_ = deferred_query;
  };
};

HRESULT
CreateOcclusionQuery(MTLD3D11Device *pDevice, const D3D11_QUERY_DESC1 *pDesc, ID3D11Query1 **ppQuery) {
  if (ppQuery) {
    *ppQuery = ref(new OcclusionQuery(pDevice, pDesc));
    return S_OK;
  }
  return S_FALSE;
}

class MTLD3D11StreamOutputQueryImpl : public MTLD3DQueryBase<MTLD3D11StreamOutputQuery> {
  using MTLD3DQueryBase<MTLD3D11StreamOutputQuery>::MTLD3DQueryBase;

  bool building_ = false;
  Rc<StreamOutputQuery> query_;

  virtual UINT STDMETHODCALLTYPE
  GetDataSize() override {
    return IsPredicate(desc_.Query) ? sizeof(BOOL) : sizeof(D3D11_QUERY_DATA_SO_STATISTICS);
  };

  virtual HRESULT
  GetData(void *data) override {
    if (building_)
      return DXGI_ERROR_INVALID_CALL;
    StreamOutputStatistics value;
    if (query_.ptr() && !query_->getValue(&value))
      return S_FALSE;
    // the code of a vertex shader writes stream 0 alone
    if (desc_.Query >= D3D11_QUERY_SO_STATISTICS_STREAM1)
      value = {};
    if (!data)
      return S_OK;
    if (IsPredicate(desc_.Query))
      *(BOOL *)data = value.written != value.needed;
    else
      *(D3D11_QUERY_DATA_SO_STATISTICS *)data = {value.written, value.needed};
    return S_OK;
  }

  virtual StreamOutputQuery *
  Begin() override {
    building_ = true;
    query_ = new StreamOutputQuery();
    return query_.ptr();
  };

  virtual StreamOutputQuery *
  End() override {
    // an End() alone counts nothing
    if (!building_)
      query_ = nullptr;
    building_ = false;
    return query_.ptr();
  };
};

HRESULT
CreateStreamOutputQuery(MTLD3D11Device *pDevice, const D3D11_QUERY_DESC1 *pDesc, ID3D11Query1 **ppQuery) {
  *ppQuery = ref(new MTLD3D11StreamOutputQueryImpl(pDevice, pDesc));
  return S_OK;
}

class MTLD3D11TimestampQueryImpl : public MTLD3DQueryBase<MTLD3D11TimestampQuery> {
  using MTLD3DQueryBase<MTLD3D11TimestampQuery>::MTLD3DQueryBase;

  QueryState state_ = QueryState::Signaled;

  Rc<TimestampQuery> query_ = new TimestampQuery();
  uint64_t latest_value_ = 0;

  virtual UINT STDMETHODCALLTYPE
  GetDataSize() override {
    return sizeof(UINT64);
  };

  virtual HRESULT
  GetData(void *data) override {
    if (state_ == QueryState::Signaled || query_->getValue(&latest_value_)) {
      *((uint64_t *)data) = latest_value_;
      query_ = new TimestampQuery();
      state_ = QueryState::Signaled;
      return S_OK;
    }
    return S_FALSE;
  }

  virtual TimestampQuery *
  End() override {
    if (state_ == QueryState::Issued) {
      // discard previous query
      query_ = new TimestampQuery();
    }
    state_ = QueryState::Issued;
    return query_.ptr();
  };
};

HRESULT
CreateTimestampQuery(MTLD3D11Device *pDevice, const D3D11_QUERY_DESC1 *pDesc, ID3D11Query1 **ppQuery) {
  if (ppQuery) {
    *ppQuery = ref(new MTLD3D11TimestampQueryImpl(pDevice, pDesc));
    return S_OK;
  }
  return S_FALSE;
}

} // namespace dxmt